// Train one model and export its final coordinates. No evaluation data is loaded.
#include "recipe.hpp"
#include <cfenv>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <zlib.h>
#if defined(__APPLE__) && !defined(USE_OPENSSL)
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/evp.h>
#endif
#ifdef __FAST_MATH__
#error Build with strict floating point
#endif
namespace digit {
using std::string;
namespace fs = std::filesystem;
static_assert(sizeof(float) == 4 && sizeof(double) == 8 && std::numeric_limits<float>::is_iec559);
constexpr char usage[] =
    "train --model 511|377 --seed N --images FILE.gz --labels FILE.gz --output NEW_DIR\n"
    "      [--pairing aligned|scrambled|cyclic]\n"
    "Seed is a positive 32-bit integer. Pairing selects the shorter 377 experiment.\n";
struct Options {
    Recipe recipe;
    fs::path images, labels, out;
};
Options parse(const vector<string> &args) {
    std::map<string, string> fields;
    need(args.size() % 2 == 0, "missing value");
    for (size_t i = 0; i < args.size(); i += 2) {
        const auto &key = args[i];
        need(key == "--images" || key == "--labels" || key == "--model" || key == "--seed" ||
                 key == "--output" || key == "--pairing",
             "unknown argument");
        need(!args[i + 1].empty() && fields.emplace(key, args[i + 1]).second,
             "empty or repeated option");
    }
    for (auto key : {"--images", "--labels", "--seed", "--model", "--output"})
        need(fields.count(key) == 1, "missing required option");
    uint64_t root = 0;
    for (char c : fields.at("--seed")) {
        need(c >= '0' && c <= '9', "expected decimal seed");
        root = 10 * root + (c - '0');
        need(root <= UINT32_MAX, "seed exceeds uint32");
    }
    string model = fields.at("--model");
    need(model == "511" || model == "377", "model must be 511 or 377");
    bool comparison = fields.count("--pairing");
    Pairing rule = Pairing::aligned;
    if (comparison) {
        string name = fields.at("--pairing");
        if (name == "scrambled")
            rule = Pairing::scrambled;
        else if (name == "cyclic")
            rule = Pairing::cyclic;
        else
            need(name == "aligned", "invalid pairing");
    }
    return {Recipe(model == "511" ? 511 : 377, uint32_t(root), comparison, rule),
            fields.at("--images"), fields.at("--labels"), fields.at("--output")};
}
string sha(const string &bytes) {
    unsigned char h[32];
#if defined(__APPLE__) && !defined(USE_OPENSSL)
    need(bytes.size() <= UINT32_MAX && CC_SHA256(bytes.data(), CC_LONG(bytes.size()), h),
         "SHA-256");
#else
    unsigned n = 0;
    need(EVP_Digest(bytes.data(), bytes.size(), h, &n, EVP_sha256(), nullptr) == 1 && n == 32,
         "SHA-256");
#endif
    string s;
    for (unsigned char b : h) {
        s += "0123456789abcdef"[b >> 4];
        s += "0123456789abcdef"[b & 15];
    }
    return s;
}
string readFile(const fs::path &p, size_t cap) {
    need(fs::is_regular_file(p), "expected a local regular file");
    auto n = fs::file_size(p);
    need(n && n <= cap, "file size");
    string b(n, 0);
    std::ifstream in(p, std::ios::binary);
    need(in.read(b.data(), n) && in.peek() == std::char_traits<char>::eof() && !in.bad(),
         "file read");
    return b;
}
void save(const fs::path &path, const string &bytes) {
    std::ofstream f(path, std::ios::binary);
    f.write(bytes.data(), bytes.size());
    f.close();
    need(f.good() && readFile(path, bytes.size()) == bytes, "output verification failed");
}
string decode(const string &gzip, bool image) {
    int header = image ? 16 : 8, stride = image ? area : 1, extent = header + 60000 * stride;
    string raw(extent + 1, 0);
    z_stream z{};
    z.next_in = (Bytef *)gzip.data();
    z.avail_in = uInt(gzip.size());
    z.next_out = reinterpret_cast<Bytef *>(raw.data());
    z.avail_out = uInt(raw.size());
    need(inflateInit2(&z, 16 + MAX_WBITS) == Z_OK, "gzip initialization");
    bool exact =
        inflate(&z, Z_FINISH) == Z_STREAM_END && !z.avail_in && z.total_out == size_t(extent);
    need(inflateEnd(&z) == Z_OK && exact, "expected one complete gzip member");
    auto field = [&](int offset) {
        uint32_t word = 0;
        for (int j = 0; j < 4; j++)
            word = (word << 8) | uint8_t(raw[offset + j]);
        return word;
    };
    need(field(0) == (image ? 2051u : 2049u) && field(4) == 60000 &&
             (!image || (field(8) == side && field(12) == side)),
         "training IDX header");
    if (!image)
        for (int i = header; i < extent; i++)
            need(uint8_t(raw[i]) < 10, "digit label");
    return raw.substr(header, fitRows * stride);
}
string prefix(const fs::path &path, bool image) {
    const char *archiveHash =
        image ? "440fcabf73cc546fa21475e81ea370265605f56be210a4024d2ca8f203523609"
              : "3552534a0a558bbed6aed32b30c495cca23d567ec52cac8be1a0730e8010255c";
    const char *rowsHash = image
                               ? "14c087820ce35955fe2c466e485cdadf68c2a19e93c80e5329ad2dece2681f03"
                               : "480f85fa3c4455a4cd1819493bed72a8c8092e1b83e53c36af2584b498812d7c";
    const string gzip = readFile(path, 16u << 20);
    need(sha(gzip) == archiveHash,
         image ? "training image hash mismatch" : "training label hash mismatch");
    auto rows = decode(gzip, image);
    need(sha(rows) == rowsHash, "fitting prefix hash mismatch");
    return rows;
}

// A private scratch round trip preserves the original 511 reload boundaries.
// All numerical state is restored. The next batch regenerates every activation.
void reload(Trainer &t, const fs::path &dir) {
    auto encode = [](const State &s, uint64_t cursor) {
        string b;
        b.append(reinterpret_cast<const char *>(&s.step), sizeof(s.step));
        b.append(reinterpret_cast<const char *>(&cursor), sizeof(cursor));
        for (auto a : {&s.master, &s.m, &s.v, &s.ema})
            b.append(reinterpret_cast<const char *>(a->data()), a->size() * sizeof(float));
        return b;
    };
    auto path = dir / "state.tmp";
    string original = encode(t.state, t.sampler.stream);
    save(path, original);
    string saved = readFile(path, original.size());
    State next(t.recipe);
    uint64_t stream = 0;
    size_t pos = 0;
    auto take = [&](void *dst, size_t n) {
        need(pos + n <= saved.size(), "short scratch state");
        std::memcpy(dst, saved.data() + pos, n);
        pos += n;
    };
    take(&next.step, sizeof(next.step));
    take(&stream, sizeof(stream));
    for (auto a : {&next.master, &next.m, &next.v, &next.ema})
        take(a->data(), a->size() * sizeof(float));
    need(pos == saved.size() && encode(next, stream) == original, "state changed at reload");
    t.state = std::move(next);
    t.sampler.stream = stream;
    need(fs::remove(path), "cannot remove scratch state");
}

void put(string &b, uint32_t u) {
    for (int j = 0; j < 4; j++)
        b.push_back(char((u >> (8 * j)) & 255));
}
string packet(const Recipe &r, const Values &values) {
    need(int(values.size()) == r.shape.p, "packet size");
    string b;
    if (r.augmented()) {
        b = "D438";
        for (int w : r.shape.widths)
            put(b, w);
        put(b, r.shape.p);
    } else if (!r.historical()) {
        constexpr uint32_t rawMasterVersion = 0x4d313501u;
        for (uint32_t x :
             {rawMasterVersion, 0u, r.seed, uint32_t(r.steps), uint32_t(r.steps), 377u, 0u})
            put(b, x);
    }
    for (float x : values) {
        need(std::isfinite(x), "invalid export");
        uint32_t bits;
        std::memcpy(&bits, &x, sizeof(bits));
        put(b, bits);
    }
    if (r.augmented())
        put(b, crc32(0, reinterpret_cast<const Bytef *>(b.data()), uInt(b.size())));
    return b;
}
string ruleName(Pairing rule) {
    return rule == Pairing::aligned ? "aligned" : rule == Pairing::cyclic ? "cyclic" : "scrambled";
}
void finish(Trainer &t, const fs::path &dir) {
    const auto &r = t.recipe;
    need(t.state.step == r.steps, "incomplete training");
    t.engine.load(t.state.master);
    auto output = [&](string name, const Values &w) {
        string b = packet(r, w);
        save(dir / name, b);
        std::cout << name << " bytes=" << b.size() << " sha256=" << sha(b) << "\n";
    };
    if (r.historical())
        output("pairing-" + ruleName(r.shape.pairing) + ".f32", t.state.master);
    else {
        output("master.bin", t.state.master);
        if (r.augmented())
            output("ema.bin", t.state.ema);
    }
}
void setup() {
    need(std::fegetround() == FE_TONEAREST, "round to nearest required");
#ifdef USE_ACCELERATE
    need(!BLASSetThreading(BLAS_THREADING_SINGLE_THREADED) &&
             BLASGetThreading() == BLAS_THREADING_SINGLE_THREADED,
         "single thread required");
    std::cout << "backend=Accelerate\n";
#else
    std::cout << "backend=portable\n";
#endif
}
void train(const Options &o) {
    const Recipe &r = o.recipe;
    need(!fs::exists(o.out), "choose a new output directory");
    auto images = prefix(o.images, true);
    Data data{std::move(images), prefix(o.labels, false)};
    need(fs::create_directory(o.out), "cannot create output directory");
    Trainer t(r);
    std::cout << "model=" << r.shape.p << " seed=" << r.seed
              << " pairing=" << ruleName(r.shape.pairing) << " updates=" << r.steps
              << " batch=" << r.batch << " final=" << (r.augmented() ? "EMA" : "master")
              << std::endl;
    constexpr int reloadEvery = 1024;
    while (t.state.step < r.steps) {
        double loss = t.advance(data);
        if (t.state.step % reloadEvery == 0 || t.state.step == r.steps) {
            if (r.augmented())
                reload(t, o.out);
            std::cout << t.state.step << "/" << r.steps << " batch_loss=" << loss << std::endl;
        }
    }
    finish(t, o.out);
}
} // namespace digit

int main(int argc, char **argv) try {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << digit::usage;
        return 0;
    }
    auto options = digit::parse({argv + 1, argv + argc});
    digit::setup();
    digit::train(options);
    return 0;
} catch (const std::exception &e) {
    std::cerr << "training stopped: " << e.what() << "\n" << digit::usage;
    return 1;
}
