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
#include <CommonCrypto/CommonDigest.h>
#ifdef __FAST_MATH__
#error Build with strict floating point
#endif
namespace digit {
using std::string;
namespace fs = std::filesystem;
static_assert(sizeof(float) == 4 && sizeof(double) == 8 && std::numeric_limits<float>::is_iec559);
constexpr char usage[] =
    "train ordinary --images FILE.gz --labels FILE.gz --seed N --output NEW_DIR\n"
    "train ordinary --self-test | --help\n"
    "Ordinary 511, D option 0. Seed must be 1..4294967295. Returns ema.bin.\n";
struct Options {
    Recipe recipe;
    fs::path images, labels, out;
};
Options parse(const vector<string> &args) {
    std::map<string, string> fields;
    need(args.size() % 2 == 0, "missing value");
    for (size_t i = 0; i < args.size(); i += 2) {
        const auto &key = args[i];
        need(key == "--images" || key == "--labels" || key == "--seed" || key == "--output",
             "unknown argument");
        need(!args[i + 1].empty() && fields.emplace(key, args[i + 1]).second,
             "empty or repeated option");
    }
    for (auto key : {"--images", "--labels", "--seed", "--output"})
        need(fields.count(key) == 1, "missing required option");
    uint64_t root = 0;
    for (char c : fields.at("--seed")) {
        need(c >= '0' && c <= '9', "expected decimal seed");
        root = 10 * root + (c - '0');
        need(root <= UINT32_MAX, "seed exceeds uint32");
    }
    return {Recipe(uint32_t(root)),
            fields.at("--images"), fields.at("--labels"), fields.at("--output")};
}
string sha(const string &bytes) {
    unsigned char h[32];
    need(bytes.size() <= UINT32_MAX && CC_SHA256(bytes.data(), CC_LONG(bytes.size()), h),
         "SHA-256");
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
    string b = "I137";
    for (int w : r.shape.widths)
        put(b, w);
    put(b, r.shape.p);
    for (float x : values) {
        need(std::isfinite(x), "invalid export");
        uint32_t bits;
        std::memcpy(&bits, &x, sizeof(bits));
        put(b, bits);
    }
    put(b, crc32(0, reinterpret_cast<const Bytef *>(b.data()), uInt(b.size())));
    return b;
}

void setup() {
    need(std::fegetround() == FE_TONEAREST, "round to nearest required");
    need(!BLASSetThreading(BLAS_THREADING_SINGLE_THREADED) &&
             BLASGetThreading() == BLAS_THREADING_SINGLE_THREADED,
         "single-thread Accelerate required");
}

void finish(Trainer &t, const fs::path &dir) {
    const Recipe &r = t.recipe;
    need(t.state.step == r.steps, "incomplete training");
    t.engine.load(t.state.ema);
    const string bytes = packet(r, t.state.ema);
    need(bytes.size() == 2076, "unexpected EMA length");
    save(dir / "ema.bin", bytes);
    const string receipt =
        "shape=7,7,8,8,8\nparameters=511\nseed=" + std::to_string(r.seed) +
        "\nrecipe=D-option-0\nrole=ordinary511-EMA\nupdates=" + std::to_string(t.state.step) +
        "\nbatch=256\noutput=ema.bin\nformat=I137\nbytes=2076\nsha256=" + sha(bytes) + "\n";
    // Write completion last. A failed run is never resumed.
    save(dir / "receipt.tmp", receipt);
    fs::rename(dir / "receipt.tmp", dir / "receipt.txt");
    std::cout << receipt;
}

void train(const Options &o) {
    need(!fs::exists(fs::symlink_status(o.out)), "choose a new output directory");
    Data data{prefix(o.images, true), prefix(o.labels, false)};
    need(fs::create_directory(o.out), "cannot create output directory");
    Trainer t(o.recipe);
    std::cout << "Ordinary 511, D option 0, seed " << o.recipe.seed << std::endl;
    while (t.state.step < Recipe::steps) {
        double loss = t.advance(data);
        if (t.state.step % 1024 == 0 || t.state.step == Recipe::steps) {
            reload(t, o.out);
            std::cout << t.state.step << "/" << Recipe::steps << " batch_loss=" << loss
                      << std::endl;
        }
    }
    finish(t, o.out);
}
} // namespace digit

#include "synthetic.hpp"

int main(int argc, char **argv) try {
    if (argc == 2 && std::string(argv[1]) == "--help") {
        std::cout << digit::usage;
        return 0;
    }
    if (argc == 2 && std::string(argv[1]) == "--self-test") {
        digit::setup();
        digit::selfTest();
        return 0;
    }
    auto options = digit::parse({argv + 1, argv + argc});
    digit::setup();
    digit::train(options);
    return 0;
} catch (const std::exception &e) {
    std::cerr << "ordinary stopped: " << e.what() << "\n" << digit::usage;
    return 1;
}
