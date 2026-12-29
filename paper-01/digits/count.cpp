// Offline counts only. Build with strict C++17, zlib and (outside macOS)
// libcrypto.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#if defined(__FAST_MATH__)
#error Use strict floating point
#endif
#ifdef __APPLE__
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/sha.h>
#endif
#include <zlib.h>
namespace {
using namespace std;
static_assert(sizeof(float) == 4 && numeric_limits<float>::is_iec559 &&
              sizeof(double) == 8 && numeric_limits<double>::is_iec559);
using Widths = array<int, 5>;
constexpr Widths d = {3, 2, 2, 3, 3}, v = {3, 2, 2, 2, 2},
                 old = {4, 2, 2, 3, 2}, ordinary = {7, 7, 8, 8, 8};
struct Shape {
  Widths w;
  int g, s = 0, p = 0, h;
  Shape(Widths a, int group = 8) : w(a), g(group), h(1 + g * w[4]) {
    for (int i = 0; i < 5; i++) {
      s += w[i];
      if (i)
        p += w[i - 1] * w[i];
    }
  }
  int full() const { return 9 * w[0] + 36 + 5 * s + g * p + 10 * h; }
  int direct() const { return 9 * w[0] + 20 + 3 * s + g * p + 9 * h; }
  int inner() const { return g * (9 * w[0] + 10 * s + g * p) + 10 * h; }
};
void check(bool ok, const char *why) {
  if (!ok)
    throw runtime_error(why);
}
const char *help = R"(Usage
  count                       Compare shapes without loading a model
  count --formulas            Show equations, assumptions and rank evidence
  count --curve               Compare six pairs of direct layouts
  count [--layers] FORMAT FILE SHA256
  count [--layers] bundle FILE SHA256 PREFIX_SHA256
  count [--layers] record FILE RECORD RECORD_SHA256

Formats
  pack       Seven consecutive arrays (578 x 3, 499 x 3, reconstructed 511)
  bundle     Same 14,968-byte prefix, then complete EMA and master packets
  ema        Direct D4 511, fit/ema.bin with header and CRC
  master     Direct D4 377, fit/master.bin with header
  ordinary   Ordinary 511 EMA with header and CRC
  plain      Plain 697, flat FP32
  direct     Bare 511 in paper order, declared directly trained
  rebuilt    Same order, declared converted from 578
  record     Read an existing count-v1 declaration and verify both hashes

Example   ./count --layers ema fit/ema.bin "$TRUSTED_SHA256"
For bundle, also supply the trusted digest of the first 14,968 bytes.
The optional layer table shows stored and expanded nonzeros by component.
Use the trusted lowercase SHA-256 of the whole file, or of the declaration
in record mode. A digest calculated from the untrusted input itself cannot
detect swaps. Files are little-endian. An export alone cannot certify a fit.
)";
void shapes(ostream &out, bool curve) {
  auto line = [&](string name, string slots, string trained, string words,
                  string bytes, string inner, string enough) {
    out << left << setw(22) << name << right << setw(7) << slots << setw(9)
        << trained << setw(8) << words << setw(9) << bytes << setw(9) << inner
        << setw(10) << enough << '\n';
  };
  line("Model", "Slots", "Trained", "Words", "Bytes", "Inner", "Suffices");
  auto row = [&](string name, Shape a, bool full = false,
                 bool converted = false) {
    int n = full ? a.full() : a.direct(), r = converted ? a.full() : n;
    line(name, to_string(r), (full || converted) ? to_string(r) : "?",
         to_string(n), to_string(4 * n), to_string(a.inner()),
         to_string(a.direct()) + ((full || converted) ? "*" : ""));
  };
  if (curve) {
    Widths o[] = {{5, 6, 6, 7, 5}, {7, 5, 5, 6, 7},  {6, 6, 7, 7, 8},
                  ordinary,        {7, 10, 8, 9, 9}, {7, 7, 11, 11, 11}};
    Widths a[] = {{2, 2, 2, 2, 2}, v, {2, 2, 2, 2, 3}, d, {3, 3, 3, 3, 3},
                  {4, 4, 3, 3, 3}};
    for (int i = 0; i < 6; i++)
      for (int g : {8, 1}) {
        Shape m(g == 8 ? a[i] : o[i], g);
        string name = g == 8 ? "D4 " : "Ordinary ";
        for (int j = 0; j < 5; j++)
          name += (j ? "," : "") + to_string(m.w[j]);
        row(name, m);
      }
  } else {
    row("D4 direct 377", v);
    row("D4 original 499", old, true);
    row("D4 direct 511", d);
    row("D4 original 578", d, true);
    row("D4 rebuilt 511", d, false, true);
    row("Ordinary 511", Shape(ordinary, 1));
    line("JoshWarn", "697", "?", "?", "?", "697", "620*");
    line("HexHowells", "820", "?", "?", "?", "?", "?");
    out << "\nHexHowells reports 575 nonzeros after pruning. The driver "
           "configures 820.\n"
           "Ordinary 511 defines 766 positions. Skipping the fixed class uses "
           "757.\n";
  }
  out << "\nSlots are by design. Trained counts are historical reports. ? "
         "means unknown.\n"
         "Words and bytes are flat FP32 layouts, excluding wrappers. Inner "
         "counts\n"
         "defined positions including biases and all classes. * requires "
         "conditions.\n"
         "No file read. Use --formulas for the arithmetic or --help to inspect "
         "a file.\n";
}
const char *formulas = R"(Filter counts
  Widths    377 = 3,2,2,2,2    499 = 4,2,2,3,2    578 and 511 = 3,2,2,3,3
  Ordinary  511 = 7,7,8,8,8    g = 8 for D4 and 1 for ordinary
  S = sum of widths, P = sum of adjacent products, H = g * last + 1
  B = 9 * first + g * P                         stem and mixers
  Full       B + 36 + 4S + S + 10H             basis, filters, biases, head
  Direct     B + 20 + 3S + 9H                  fixed pivots and class 9
  Inner      g * (B + 9S + S) + 10H            includes every tied copy
  One FP32 word costs 4 bytes. No support is inferred from a shape.

A valid leading basis block, nonzero transformed pivots, positive scales
and a common class shift permit the reduced coordinates in real arithmetic.
A hidden bias becomes (1 - squared row norm) / 2. The 578 to 511 conversion
does not change training history. A directly trained 511 has another history.

JoshWarn     60 + 89 + 99 + 181 + 178 + 90 = 697
             697 - 30 depth pivots - 38 positive scales - 9 shifts = 620
             conditional coordinates. The supplied pivots must be usable.
HexHowells   72 + 190 + 188 + 370 = 820 configured. The reported 575
             counts survivors after pruning. File provenance is unverified.

Sufficiency gives an upper bound. Separate score-difference Jacobian checks
on 512 inputs found local numerical rank 511 for three historical 578 fits
and 620 for two generated 697 controls (relative cutoff 1e-10). This is
neither a universal minimum nor a rank measurement of the file you supply.
)";
string sha(const string &data) {
  unsigned char d[32];
#ifdef __APPLE__
  CC_SHA256(data.data(), static_cast<CC_LONG>(data.size()), d);
#else
  check(SHA256(reinterpret_cast<const unsigned char *>(data.data()),
               data.size(), d),
        "SHA256");
#endif
  string out;
  for (unsigned c : d) {
    constexpr char hex[] = "0123456789abcdef";
    out += hex[c >> 4];
    out += hex[c & 15];
  }
  return out;
}
uint32_t word(const string &s, size_t pos) {
  uint32_t x = 0;
  for (int i = 3; i >= 0; --i)
    x = (x << 8) | static_cast<unsigned char>(s.at(pos + i));
  return x;
}

struct Profile {
  string name, role, stage, order;
  int n, before, after;
};
Profile identify(const string &p, const string &r, const string &s) {
  if (p == "demo511" && r == "example" && s == "ema216")
    return {p, r, s, "paper", 511, 180, 64};
  if (p == "paper511" && (r == "direct" || r == "converted578") &&
      s == "coordinates")
    return {p, r, s, "paper", 511, 0, 0};
  if (p == "d4-511" && r == "direct" &&
      (s == "terminal-master" || s == "terminal-ema"))
    return {p, r, s, "native", 511, 28, 4};
  if (p == "d4-377" && r == "direct377.master.v1" && s == "terminal-master")
    return {p, r, s, "native", 377, 28, 0};
  if (p == "ordinary511" && r == "O" && s == "terminal-ema")
    return {p, r, s, "native", 511, 28, 4};
  if (p == "plain697" &&
      (((r == "M" || r == "T" || r == "MT") && s == "terminal-ema") ||
       (r == "A" && (s == "last-master" || s == "best-master" ||
                     s == "returned-last" || s == "returned-best"))))
    return {p, r, s, "hwio", 697, 0, 0};
  throw std::runtime_error("profile, role or stage");
}

void envelope(const Profile &p, const string &file) {
  if (p.name == "demo511") {
    const string header = "generated-v1 D4 3,2,2,3,3 FP32LE 511 "
                          "init=draw=4400101 views=1234 arm=0"
                          " step=216 draws=55296 role=EMA layout=paper\n";
    check(file.substr(0, 115) == header && file.at(179) == '\n',
          "example header");
    check(sha(file.substr(0, 2224)) == file.substr(2224), "example body");
    check(
        sha(file) ==
            "952c389d69d260a257cc5b4520c2280e1997e9b3316e149d7fe41be09642fd5a",
        "example identity");
  } else if (p.name == "d4-377") {
    check(word(file, 0) == 0x4d313501 && word(file, 4) == 0 &&
              word(file, 8) != 0 && word(file, 12) == 32768 &&
              word(file, 16) == 32768 && word(file, 20) == 377 &&
              word(file, 24) == 0,
          "377 master header");
  } else if (p.after == 4) {
    const bool d4 = p.name == "d4-511";
    const uint32_t w[] = {3, 2, 2, 3, 3, 7, 7, 8, 8, 8};
    check(file.substr(0, 4) == (d4 ? "D438" : "I137") && word(file, 24) == 511,
          "511 type");
    for (int i = 0; i < 5; ++i)
      check(word(file, 4 + 4 * i) == w[(d4 ? 0 : 5) + i], "widths");
    const auto *b = reinterpret_cast<const Bytef *>(file.data());
    check(crc32(0, b, 2072) == word(file, 2072), "CRC32");
  }
}

string readFile(const char *path, size_t limit, const string &pin) {
  struct File {
    int fd;
    ~File() {
      if (fd >= 0)
        close(fd);
    }
  } f{open(path, O_RDONLY | O_NONBLOCK | O_NOFOLLOW)};
  struct stat st{};
  check(f.fd >= 0 && !fstat(f.fd, &st) && S_ISREG(st.st_mode),
        "expected a regular file");
  check(st.st_size > 0 && uint64_t(st.st_size) <= limit, "file size");
  string b(size_t(st.st_size), 0);
  for (size_t at = 0; at < b.size();) {
    auto n = read(f.fd, b.data() + at, b.size() - at);
    check(n > 0, "short read");
    at += size_t(n);
  }
  char c;
  check(read(f.fd, &c, 1) == 0, "trailing bytes");
  check(sha(b) == pin, "SHA-256 mismatch");
  return b;
}
struct Part {
  string name;
  int at, n, nz = 0, inner = 0, support = 0;
};
struct Array {
  vector<float> x;
  vector<Part> parts;
  int at = 0;
  explicit Array(const string &bytes) {
    for (size_t i = 0; i < bytes.size(); i += 4) {
      uint32_t bits = word(bytes, i);
      check((bits & 0x7f800000u) != 0x7f800000u, "nonfinite word");
      float a;
      memcpy(&a, &bits, 4);
      x.push_back(a);
    }
    parts.reserve(32);
  }
  // For stem and mixers, rotation and relative orientation only permute
  // positions. Each stored nonzero occurs exactly g times in the lift.
  int take(string name, int n, int copies = 1) {
    check(at + n <= int(x.size()), "short array");
    Part t{name, at, n};
    for (int i = 0; i < n; i++)
      t.nz += x[at++] != 0;
    t.inner = copies * n;
    t.support = copies * t.nz;
    parts.push_back(t);
    return int(parts.size()) - 1;
  }
  float value(int id, int k) const {
    const Part &a = parts.at(id);
    check(k >= 0 && k < a.n, "field boundary");
    return x[a.at + k];
  }
  void plain() {
    int w[] = {6, 5, 9, 10, 8};
    take("stem", 54);
    take("bias0", 6);
    for (int i = 1; i < 5; i++) {
      take("depth" + to_string(i - 1), 9 * w[i - 1]);
      take("mix" + to_string(i), w[i - 1] * w[i]);
      take("bias" + to_string(i), w[i]);
    }
    take("head", 80);
    take("intercept", 10);
  }
  void filters(Shape m, bool full, bool native) {
    const auto &w = m.w;
    int g = m.g;
    array<int, 5> incoming{}, depth{}, bias{};
    auto mix = [&](int i) {
      incoming[i] = take("mix" + to_string(i), g * w[i - 1] * w[i], g);
    };
    auto coef = [&](int i) {
      depth[i] = take("depth" + to_string(i), w[i] * (full ? 4 : 3), 0);
    };
    auto hidden = [&](int i) {
      bias[i] = take("bias" + to_string(i), full ? w[i] : 0, g);
    };
    incoming[0] = take("stem", 9 * w[0], g);
    bool interleave = full && w == old;
    if (interleave)
      hidden(0);
    if (native)
      for (int i = 1; i < 5; i++)
        mix(i);
    int basis = take("basis", full ? 36 : 20, 0);
    for (int i = 0; i < 5; i++) {
      coef(i);
      if (interleave && i < 4) {
        mix(i + 1);
        hidden(i + 1);
      }
    }
    if (!native && !interleave)
      for (int i = 1; i < 5; i++)
        mix(i);
    if (!interleave)
      for (int i = 0; i < 5; i++)
        hidden(i);
    int head = take("head", (full ? 10 : 9) * m.h);
    parts[head].inner = 10 * m.h;
    // Count actual generated taps, including cancellation. No predictions.
    for (int i = 0; i < 5; i++) {
      Part &t = parts[depth[i]];
      for (int r = 0; r < w[i]; r++) {
        for (int p = 0; p < 9; p++) {
          float z = 0;
          for (int k = 0; k < 4; k++) {
            float b = full    ? value(basis, 9 * k + p)
                      : p < 4 ? float(k == p)
                              : value(basis, 5 * k + p - 4);
            float a = full     ? value(depth[i], 4 * r + k)
                      : k == 0 ? 1.f
                               : value(depth[i], 3 * r + k - 1);
            z += a * b;
          }
          check(isfinite(z), "nonfinite generated tap");
          t.inner += g;
          t.support += g * (z != 0);
        }
        if (full)
          continue;
        // Native generators use float. The paper reconstruction uses double.
        int len = parts[incoming[i]].n / w[i];
        double sum = 0;
        float sq = 0;
        for (int k = 0; k < len; k++) {
          float a = value(incoming[i], len * r + k);
          if (native)
            sq += a * a;
          else
            sum += double(a) * a;
        }
        double val = native ? (1.f - sq) * .5f : (1. - sum) * .5;
        check(isfinite(val) && abs(val) <= numeric_limits<float>::max(),
              "nonfinite generated bias");
        parts[bias[i]].inner += g;
        parts[bias[i]].support += g * (float(val) != 0);
      }
    }
  }
  void print(ostream &out, const string &label, int slots, int expected,
             bool detail) {
    check(at == int(x.size()), "extra array words");
    int nz = 0, inner = 0, support = 0;
    for (const auto &t : parts) {
      nz += t.nz;
      inner += t.inner;
      support += t.support;
    }
    check(inner == expected, "expansion count");
    out << left << setw(19) << label << right << setw(7) << slots << setw(8)
        << at << setw(8) << nz << setw(9) << 4 * at << setw(9) << inner
        << setw(10) << support << '\n';
    if (detail) {
      out << "  Field             Start   Words      NZ    Inner  Inner NZ\n";
      for (const auto &t : parts)
        out << "  " << left << setw(16) << t.name << right << setw(6)
            << (t.n ? to_string(t.at) : "-") << setw(8) << t.n << setw(8)
            << t.nz << setw(9) << t.inner << setw(10) << t.support << '\n';
    }
  }
};
void inspect(ostream &out, string fmt, const char *path, string pin,
             const char *record, bool detail, const char *prefix) {
  string text;
  Profile p{};
  bool pack = fmt == "pack" || prefix;
  if (record) {
    text = readFile(record, 512, pin);
    string version, model, role, stage, order, kind, scope;
    istringstream in(text);
    check(bool(in >> version >> model >> role >> stage >> order >> kind >>
               scope >> pin),
          "declaration");
    p = identify(model, role, stage);
    fmt = p.name;
  } else if (fmt == "ema")
    p = identify("d4-511", "direct", "terminal-ema");
  else if (fmt == "master")
    p = identify("d4-377", "direct377.master.v1", "terminal-master");
  else if (fmt == "ordinary")
    p = identify("ordinary511", "O", "terminal-ema");
  else if (fmt == "direct" || fmt == "rebuilt")
    p = identify("paper511", fmt == "direct" ? "direct" : "converted578",
                 "coordinates");
  else if (fmt == "plain")
    p = {"plain697", "unspecified", "unknown", "hwio", 697, 0, 0};
  else
    check(pack, "unknown format (see --help)");
  int bytes = pack ? 14968 : p.before + 4 * p.n + p.after;
  string file = readFile(path, prefix ? 51088 : bytes, pin);
  if (prefix) {
    check(file.size() >= 14968 && sha(file.substr(0, 14968)) == prefix,
          "pack prefix");
    out << "File " << file.size() << " bytes including all wrappers\nSHA-256 "
        << pin << "\n";
  } else {
    check(int(file.size()) == bytes, "wrong length");
    out << "File " << bytes << " bytes = " << p.before << " header + "
        << bytes - p.before - p.after << " parameter bytes + " << p.after
        << " trailer\nSHA-256 " << pin << "\n";
  }
  if (!pack) {
    envelope(p, file);
    auto body = sha(file.substr(p.before, 4 * p.n));
    if (record)
      check(text == "count-v1 " + p.name + " " + p.role + " " + p.stage + " " +
                        p.order + " fp32le parameters-only " + pin + " " +
                        body + "\n",
            "declaration mismatch");
    out << p.name << " / " << p.role << " / " << p.stage << " / " << p.order
        << " order\n";
    if (p.before || record)
      out << "Payload SHA-256 " << body << '\n';
  }
  const char *heading = "Layout               Slots   Words      NZ    Bytes   "
                        " Inner  Inner NZ\n";
  out << heading;
  if (pack) {
    // Three full 578, three interleaved 499, then one reduced 578.
    int offset = 0;
    for (int i = 0; i < 7; i++) {
      if (detail && i)
        out << '\n' << heading;
      Shape m(i < 3 || i == 6 ? d : old);
      int n = i == 6 ? m.direct() : m.full();
      Array a(file.substr(offset, 4 * n));
      offset += 4 * n;
      a.filters(m, i != 6, false);
      string name =
          i == 6 ? "rebuilt 578 / 0" : to_string(n) + " / " + to_string(i % 3);
      a.print(out, name, m.full(), m.inner(), detail);
    }
    check(offset == bytes, "pack boundary");
    int ema = 0, master = 0;
    while (offset < int(file.size())) {
      bool isD = file.compare(offset, 4, "D438") == 0;
      int ordinal = isD ? ++ema : ++master;
      check(ordinal <= 10 && !(isD && master), "packet order or count");
      Profile q =
          isD ? identify("d4-511", "direct", "terminal-ema")
              : identify("d4-377", "direct377.master.v1", "terminal-master");
      int size = q.before + 4 * q.n + q.after;
      string packet = file.substr(offset, size);
      check(int(packet.size()) == size, "truncated packet");
      envelope(q, packet);
      Shape m(isD ? d : v);
      if (detail)
        out << '\n' << heading;
      Array a(packet.substr(q.before, 4 * q.n));
      a.filters(m, false, true);
      a.print(out, string(isD ? "EMA #" : "Master #") + to_string(ordinal), q.n,
              m.inner(), detail);
      offset += size;
    }
    out << "\nThe first seven labels give recipe / start. The last of these is "
           "declared\n"
           "a reconstruction of the first fit. Conversion is unverified.\n";
    if (prefix)
      out << "Appended files span " << ema << " x 2076 B + " << master
          << " x 1536 B. Numbers reflect\n"
             "packet order only. Missing run positions require a separate "
             "catalogue.\n";
  } else {
    Array a(file.substr(p.before, 4 * p.n));
    if (p.n == 697) {
      a.plain();
      a.print(out, "plain", 697, 697, detail);
    } else {
      Shape m = p.n == 377                ? Shape(v)
                : p.name == "ordinary511" ? Shape(ordinary, 1)
                                          : Shape(d);
      bool rebuilt = p.role == "converted578";
      a.filters(m, false, p.order == "native");
      a.print(out, rebuilt ? "rebuilt 578" : fmt,
              rebuilt ? m.full() : m.direct(), m.inner(), detail);
      if (m.g == 1)
        out << "766 defined, 757 used when the fixed zero class is skipped.\n";
    }
  }
  out << "Slots follow the declared recipe. Actual training history is unknown "
         "from bytes.\n"
         "Bytes in the table cover FP32 payloads. NZ counts nonzero words.\n"
         "Inner NZ includes generated weights "
         "and biases.\n";
  if (detail)
    out << "Start is a zero-based word offset in this entry. A dash means "
           "derived.\n";
}
} // namespace
int main(int argc, char **argv) try {
  using namespace std;
  vector<string> args(argv + 1, argv + argc);
  ostringstream out;
  if (args.empty())
    shapes(out, false);
  else if (args.size() == 1 && args[0] == "--formulas")
    out << formulas;
  else if (args.size() == 1 && args[0] == "--curve")
    shapes(out, true);
  else if (args.size() == 1 && args[0] == "--help")
    out << help;
  else {
    bool detail = args.front() == "--layers";
    if (detail)
      args.erase(args.begin());
    bool record = !args.empty() && args.front() == "record";
    bool bundle = !args.empty() && args.front() == "bundle";
    if (args.size() != (record || bundle ? 4 : 3)) {
      cerr << help;
      return 2;
    }
    inspect(out, args[0], args[1].c_str(), record ? args[3] : args[2],
            record ? args[2].c_str() : nullptr, detail,
            bundle ? args[3].c_str() : nullptr);
  }
  cout << out.str() << flush;
  return cout ? 0 : 1;
} catch (const std::exception &e) {
  std::cerr << "Cannot count: " << e.what() << '\n';
  return 1;
}
