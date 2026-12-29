// Compare all archived models in fixed order, or inspect one local export.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <zlib.h>
#if defined(__APPLE__) && !defined(USE_OPENSSL)
#include <CommonCrypto/CommonDigest.h>
#else
#include <openssl/evp.h>
#endif
#if defined(__FAST_MATH__)
#error Use strict floating point
#endif

namespace digits {
using namespace std;
using Bytes = vector<uint8_t>;
using Scores = array<float, 10>;
static_assert(sizeof(float) == 4 && numeric_limits<float>::is_iec559 &&
              sizeof(double) == 8 && numeric_limits<double>::is_iec559);
constexpr int rows = 10000;
constexpr char cataloguePin[] = "a19001107309c1cebccd548959299d4a98958abf80cc5be3cfe1082240d5e4e7";
constexpr char bundlePin[] = "c2d34dac32abb563b22e67f0ecbcbc5a89cc8769e1d47d241709995ee1dd37be";
constexpr char prefixPin[] =
    "4b53ea98911920946e83df7681d0beffd05b92ac347ec3e48ef70a901b4c668d";
constexpr char xPin[] =
    "8d422c7b0a1c1c79245a5bcf07fe86e33eeafee792b84584aec276f5a2dbc4e6";
constexpr char yPin[] =
    "f7ae60f92e00ec6debd23a6088c31dbd2371eca3ffa0defaefb259924204aec6";

enum Layout { Full578, Full499, Rebuilt511 };
struct Slot {
  Layout layout;
  int seed, trained, stored, expected;
};
constexpr Slot slots[] = {
    {Full578, 0, 578, 578, 9918},   {Full578, 1, 578, 578, 9902},
    {Full578, 2, 578, 578, 9907},   {Full499, 0, 499, 499, 9890},
    {Full499, 1, 499, 499, 9879},   {Full499, 2, 499, 499, 9873},
    {Rebuilt511, 0, 578, 511, 9918}};
constexpr size_t payload() {
  size_t n = 0;
  for (auto s : slots)
    n += s.stored * 4;
  return n;
}
static_assert(payload() == 14968);
void require(bool b, const char *msg) {
  if (!b)
    throw runtime_error(msg);
}
string hash(const Bytes &b) {
  unsigned char h[32];
#if defined(__APPLE__) && !defined(USE_OPENSSL)
  require(CC_SHA256(b.data(), CC_LONG(b.size()), h) != nullptr, "SHA-256");
#else
  unsigned n = 0;
  require(EVP_Digest(b.data(), b.size(), h, &n, EVP_sha256(), nullptr) == 1 &&
              n == 32,
          "SHA-256");
#endif
  string out;
  const char *digits = "0123456789abcdef";
  for (auto c : h) {
    out += digits[c >> 4];
    out += digits[c & 15];
  }
  return out;
}
Bytes readFile(const string &path, size_t limit, const string &pin = "",
               bool exact = true) {
  struct File {
    int fd;
    ~File() {
      if (fd >= 0)
        close(fd);
    }
  } f{open(path.c_str(), O_NOFOLLOW | O_NONBLOCK | O_RDONLY)};
  struct stat st{};
  require(f.fd >= 0 && !fstat(f.fd, &st) && S_ISREG(st.st_mode) &&
              st.st_nlink == 1 && st.st_size > 0 &&
              st.st_size <= off_t(limit) &&
              (!exact || st.st_size == off_t(limit)),
          "expected a single regular file of the stated length");
  const size_t length = st.st_size;
  Bytes b(length);
  size_t i = 0;
  while (i < length) {
    auto n = read(f.fd, b.data() + i, length - i);
    require(n > 0, "short read");
    i += size_t(n);
  }
  uint8_t extra;
  require(read(f.fd, &extra, 1) == 0 && (pin.empty() || hash(b) == pin),
          "wrong file identity");
  return b;
}
Bytes gunzipExact(const Bytes &compressed, size_t size) {
  Bytes b(size + 1);
  z_stream stream{};
  stream.next_in = const_cast<Bytef *>(compressed.data());
  stream.avail_in = compressed.size();
  stream.next_out = b.data();
  stream.avail_out = b.size();
  require(inflateInit2(&stream, 31) == Z_OK, "zlib initialization");
  int ok = inflate(&stream, Z_FINISH);
  require(inflateEnd(&stream) == Z_OK && ok == Z_STREAM_END &&
              !stream.avail_in && stream.avail_out == 1,
          "expected one complete gzip member");
  b.pop_back();
  return b;
}
Bytes decode(const Bytes &compressed, bool images) {
  size_t header = images ? 16 : 8;
  Bytes b = gunzipExact(compressed, header + rows * (images ? 784 : 1));
  auto be = [&](int p) {
    uint32_t v = 0;
    for (int i = p; i < p + 4; ++i)
      v = 256 * v + b[i];
    return v;
  };
  require(be(0) == (images ? 2051u : 2049u) && be(4) == rows,
          "IDX type or count");
  if (images)
    require(be(8) == 28 && be(12) == 28, "IDX dimensions");
  else
    for (int i = 0; i < rows; ++i)
      require(b[8 + i] < 10, "label range");
  b.erase(b.begin(), b.begin() + header);
  return b;
}

// Read little-endian binary32 in the original parameter order.
struct Cursor {
  const uint8_t *p;
  int left;
  float get() {
    require(left > 0, "parameter underflow");
    uint32_t bits = 0;
    for (int k = 3; k >= 0; --k)
      bits = 256 * bits + p[k];
    float x;
    memcpy(&x, &bits, 4);
    p += 4;
    --left;
    require(isfinite(x), "nonfinite weight");
    return x;
  }
  void take(float *a, int n) {
    while (n-- > 0)
      *a++ = get();
  }
};
struct Weights {
  int w[5]{3, 2, 2, 3, 3};
  float stem[4][9]{}, basis[4][9]{}, coef[13][4]{}, mix[4][72]{}, bias[13]{},
      head[10][25]{};
  bool native = false;
  // Terminal packets use all affine rows first and compute biases in FP32.
  Weights(Cursor c, bool isD) : native(true) {
    if (!isD)
      w[3] = w[4] = 2;
    int r = 0;
    auto row = [&](float *p, int n) {
      float sq = 0;
      for (int i = 0; i < n; i++) {
        float t = p[i] = c.get();
        sq += t * t;
      }
      require(isfinite(sq), "row norm");
      bias[r++] = (1.f - sq) / 2;
    };
    for (int i = 0; i < w[0]; i++)
      row(stem[i], 9);
    for (int l = 0; l < 4; l++)
      for (int j = 0; j < w[l + 1]; j++)
        row(mix[l] + j * w[l] * 8, w[l] * 8);
    for (int i = 0; i < 4; i++) {
      basis[i][i] = 1;
      c.take(basis[i] + 4, 5);
    }
    for (int i = 0; i < r; i++) {
      coef[i][0] = 1;
      c.take(coef[i] + 1, 3);
    }
    for (int k = 0; k < 9; k++) {
      c.take(head[k], w[4] * 8);
      head[k][24] = c.get();
    }
    require(c.left == 0, "native count");
  }
  explicit Weights(Cursor c, Layout layout) {
    // Both shapes have 13 base channels. The last score column holds the output
    // bias.
    if (layout == Full499) {
      w[0] = 4;
      w[4] = 2;
      for (int j = 0; j < 4; ++j)
        c.take(stem[j], 9);
      c.take(bias, 4);
      for (auto &a : basis)
        c.take(a, 9);
      int off = 0;
      for (int l = 0; l < 5; ++l) {
        for (int j = 0; j < w[l]; ++j)
          c.take(coef[off++], 4);
        if (l < 4) {
          c.take(mix[l], 8 * w[l] * w[l + 1]);
          c.take(bias + off, w[l + 1]);
        }
      }
      for (auto &a : head)
        c.take(a, 16);
      for (auto &a : head)
        a[24] = c.get();
    } else if (layout == Full578) {
      for (int i = 0; i < 3; ++i)
        c.take(stem[i], 9);
      for (auto &a : basis)
        c.take(a, 9);
      for (auto &a : coef)
        c.take(a, 4);
      for (int l = 0; l < 4; ++l)
        c.take(mix[l], 8 * w[l] * w[l + 1]);
      c.take(bias, 13);
      for (auto &a : head)
        c.take(a, 25);
    } else {
      // Reconstruct exactly one reduced representation. Norms accumulate in
      // binary64.
      int channel = 0;
      auto row = [&](float *a, int size) {
        double sum = 0;
        for (int i = 0; i < size; ++i) {
          double v = a[i] = c.get();
          sum += v * v;
        }
        bias[channel++] = float((1 - sum) * .5);
      };
      for (int i = 0; i < 3; ++i)
        row(stem[i], 9);
      for (int i = 0; i < 4; ++i) {
        basis[i][i] = 1;
        c.take(basis[i] + 4, 5);
      }
      for (auto &a : coef) {
        a[0] = 1;
        c.take(a + 1, 3);
      }
      for (int l = 0; l < 4; ++l)
        for (int i = 0; i < w[l + 1]; ++i)
          row(mix[l] + i * w[l] * 8, w[l] * 8);
      for (int i = 0; i < 9; ++i)
        c.take(head[i], 25);
    }
    require(c.left == 0, "parameter overflow");
  }
};

int source(int h, int j) {
  int r = j / 3, c = j % 3;
  for (int k = 0; k < h % 4; ++k) {
    int t = r;
    r = c;
    c = 2 - t;
  }
  return 3 * r + (h >= 4 ? 2 - c : c);
}
int relative(int h, int g) {
  return ((h ^ g) & 4) + ((8 + (h >= 4 ? h - g : g - h)) % 4);
}
float activate(float s) { return s < 0 ? .2f * s : s; }
struct Network {
  Weights w;
  float stem[32][9]{}, depth[104][9]{}, matrix[4][24][32]{};
  explicit Network(const Weights &weights) : w(weights) {
    for (int i = 0; i < 104; ++i)
      for (int p = 0; p < 9; ++p) {
        int t = source(i % 8, p);
        if (i < 8 * w.w[0])
          stem[i][p] = w.stem[i / 8][t];
        for (int j = 0; j < 4; ++j)
          depth[i][p] += w.coef[i / 8][j] * w.basis[j][t];
      }
    for (int l = 0; l < 4; ++l)
      for (int i = 0; i < 8 * w.w[l + 1]; ++i)
        for (int j = 0; j < 8 * w.w[l]; ++j)
          matrix[l][i][j] =
              w.mix[l][8 * ((i / 8) * w.w[l] + j / 8) + relative(i % 8, j % 8)];
  }
  // Accumulate in kernel order for every pixel. No reordered dot products.
  static void conv(const float *x, const float *k, float *a, int n) {
    int side = n - 2;
    fill_n(a, side * side, 0.f);
    for (int j = 0; j < 9; ++j)
      for (int r = 0; r < side; ++r)
        for (int c = 0; c < side; ++c)
          a[r * side + c] += x[(r + j / 3) * n + c + j % 3] * k[j];
  }
  Scores operator()(const uint8_t *pixels) const {
    float x[900]{}, map[784], a[32][196], d[32][144];
    for (int i = 0; i < 784; ++i)
      x[31 + (i / 28) * 30 + i % 28] = pixels[i] / 255.f;
    for (int h = 0; h < w.w[0] * 8; ++h) {
      conv(x, stem[h], map, 30);
      for (float &v : map)
        v = activate(v + w.bias[h / 8]);
      for (int i = 0; i < 196; ++i) {
        int p = 56 * (i / 14) + 2 * (i % 14);
        a[h][i] = max(max(map[p], map[p + 1]), max(map[p + 28], map[p + 29]));
      }
    }
    int off = 0;
    for (int l = 0; l < 5; ++l) {
      int side = 14 - 2 * l, n = (side - 2) * (side - 2);
      for (int i = 0; i < 8 * w.w[l]; ++i)
        conv(a[i], depth[8 * off + i], d[i], side);
      off += w.w[l];
      if (l == 4)
        break;
      for (int i = 0; i < 8 * w.w[l + 1]; ++i) {
        fill_n(a[i], n, 0.f);
        for (int j = 0; j < 8 * w.w[l]; ++j)
          for (int k = 0; k < n; ++k)
            a[i][k] += matrix[l][i][j] * d[j][k];
        for (int k = 0; k < n; ++k)
          a[i][k] = activate(a[i][k] + w.bias[off + i / 8]);
      }
    }
    Scores y{};
    if (w.native)
      for (int k = 0; k < 10; k++)
        y[k] = w.head[k][24];
    for (int j = 0; j < 8 * w.w[4]; ++j) {
      float t = 0;
      for (int p = 0; p < 16; ++p)
        t += w.native ? d[j][p] / 16 : d[j][p];
      for (int k = 0; k < 10; ++k)
        y[k] += (w.native ? t : t / 16) * w.head[k][j];
    }
    for (int k = 0; k < 10; ++k) {
      if (!w.native)
        y[k] += w.head[k][24];
      require(isfinite(y[k]), "nonfinite output");
    }
    return y;
  }
};
int first(const Scores &y) {
  return int(max_element(y.begin(), y.end()) - y.begin());
}

struct Result {
  int hits = 0, ties = 0;
  vector<uint8_t> top;
};
template <class Model>
Result measure(const Model &model, const Bytes &images, const Bytes &labels,
               int batch = rows, int n = rows) {
  require(n > 0 && batch > 0 && images.size() == size_t(n) * 784 &&
              labels.size() == size_t(n), "row count");
  Result r;
  for (int start = 0; start < n; start += batch)
    for (int i = start; i < min(n, start + batch); ++i) {
      auto y = model(images.data() + 784 * i);
      int t = first(y);
      r.top.push_back(uint8_t(t));
      r.hits += (t == labels[i]);
      r.ties += (count(y.begin(), y.end(), y[t]) > 1);
    }
  return r;
}
int historical(const Bytes &pack, const Bytes &images, const Bytes &labels) {
  array<Result, size(slots)> results;
  size_t offset = 0;
  for (size_t i = 0; i < size(slots); ++i) {
    const auto &s = slots[i];
    Network model(Weights({pack.data() + offset, s.stored}, s.layout));
    results[i] = measure(model, images, labels);
    offset += 4 * s.stored;
  }
  bool pass = true;
  cout << "layout seed trained stored hits rows ties expected status\n";
  for (size_t i = 0; i < size(slots); ++i) {
    auto s = slots[i];
    const auto &r = results[i];
    bool ok = r.hits == s.expected;
    pass &= ok;
    cout << (s.layout == Rebuilt511 ? "reconstructed" : "original") << ' '
         << s.seed << ' ' << s.trained << ' ' << s.stored << ' ' << r.hits
         << ' ' << rows << ' ' << r.ties << ' ' << s.expected << ' '
         << (ok ? "match" : "MISMATCH") << '\n';
  }
  for (size_t start : {0u, 3u}) {
    int sum = 0;
    for (size_t j = start; j < start + 3; ++j)
      sum += results[j].hits;
    cout << "mean " << slots[start].trained << " " << sum << "/" << 3 * rows
         << " " << fixed << setprecision(4) << 100. * sum / (3 * rows) << "%\n";
  }
  int changed = 0;
  for (int i = 0; i < rows; ++i)
    changed += results[0].top[i] != results[6].top[i];
  cout << "reconstruction disagreements " << changed << endl;
  require(bool(cout), "write error");
  return pass && !changed ? 0 : 2;
}

// The two native file types use different headers and only D has a CRC trailer.
uint32_t word(const Bytes &b, size_t i) {
  uint32_t v = 0;
  for (int j = 3; j >= 0; --j)
    v = v * 256 + b.at(i * 4 + j);
  return v;
}
size_t length(bool d) { return d ? 2076 : 1536; }

// I137 is the ordinary 511-coordinate export. It has no orientation axis.
// Only the single-export path constructs this type. D438 has the same size.
struct Ordinary {
  static constexpr uint32_t tag = 0x37333149; // little-endian "I137"
  static constexpr int width[] = {7, 7, 8, 8, 8};
  float stem[7][9], mix[4][8][8]{}, bias[38], filter[38][9], head[9][9];

  explicit Ordinary(const Bytes &b) {
    require(b.size() == 2076 && word(b, 0) == tag && word(b, 6) == 511,
            "I137 header");
    for (int l = 0; l < 5; ++l)
      require(word(b, l + 1) == uint32_t(width[l]), "I137 widths");
    require(word(b, 518) == crc32(0, b.data(), 2072), "I137 checksum");
    Cursor c{b.data() + 28, 511};
    int r = 0;
    for (int l = 0; l < 5; ++l)
      for (int i = 0; i < width[l]; ++i) {
        float *row = l ? mix[l - 1][i] : stem[i];
        int n = l ? width[l - 1] : 9;
        float sq = 0;
        for (int j = 0; j < n; ++j) {
          row[j] = c.get();
          sq += row[j] * row[j];
        }
        require(isfinite(sq), "I137 row norm");
        bias[r++] = (1.f - sq) / 2;
      }
    // Four basis filters start with the identity. Channel coordinates
    // (1, a, b, c) provide the first four taps and generate the last five.
    float basis[4][5];
    for (auto &row : basis)
      c.take(row, 5);
    for (auto &k : filter) {
      k[0] = 1;
      c.take(k + 1, 3);
      for (int j = 0; j < 5; ++j) {
        float v = basis[0][j];
        for (int h = 1; h < 4; ++h)
          v += k[h] * basis[h][j];
        require(isfinite(v), "I137 filter");
        k[j + 4] = v;
      }
    }
    for (auto &row : head)
      c.take(row, 9);
    require(c.left == 0, "I137 count");
  }

  Scores operator()(const uint8_t *pixels) const {
    float x[900]{}, map[784], a[8][196], d[8][144];
    for (int i = 0; i < 784; ++i)
      x[31 + (i / 28) * 30 + i % 28] = pixels[i] / 255.f;
    for (int h = 0; h < width[0]; ++h) {
      Network::conv(x, stem[h], map, 30);
      for (float &v : map)
        v = activate(v + bias[h]);
      for (int i = 0; i < 196; ++i) {
        int p = 56 * (i / 14) + 2 * (i % 14);
        a[h][i] = max(max(map[p], map[p + 1]), max(map[p + 28], map[p + 29]));
      }
    }
    int off = 0;
    for (int l = 0; l < 5; ++l) {
      int side = 14 - 2 * l, n = (side - 2) * (side - 2);
      for (int h = 0; h < width[l]; ++h)
        Network::conv(a[h], filter[off + h], d[h], side);
      off += width[l];
      if (l == 4)
        break;
      for (int i = 0; i < width[l + 1]; ++i) {
        fill_n(a[i], n, 0.f);
        for (int j = 0; j < width[l]; ++j)
          for (int p = 0; p < n; ++p)
            a[i][p] += mix[l][i][j] * d[j][p];
        for (int p = 0; p < n; ++p)
          a[i][p] = activate(a[i][p] + bias[off + i]);
      }
    }
    Scores y{}; // class 9 stays at zero
    for (int k = 0; k < 9; ++k)
      y[k] = head[k][8];
    for (int j = 0; j < 8; ++j) {
      float pooled = 0;
      for (int p = 0; p < 16; ++p)
        pooled += d[j][p] / 16;
      for (int k = 0; k < 9; ++k)
        y[k] += head[k][j] * pooled;
    }
    for (float v : y)
      require(isfinite(v), "I137 nonfinite output");
    return y;
  }
};

Weights terminal(const Bytes &b, bool d, uint32_t seed) {
  require(b.size() == length(d), "terminal length");
  const uint32_t ema[] = {0x38333444, 3, 2, 2, 3, 3, 511};
  const uint32_t master[] = {0x4d313501, 0, seed, 32768, 32768, 377, 0};
  require(d || seed != 0, "master seed");
  for (int j = 0; j < 7; ++j)
    require(word(b, j) == (d ? ema : master)[j], "terminal header");
  if (d)
    require(word(b, 518) == crc32(0, b.data(), 2072), "EMA checksum");
  return Weights({b.data() + 28, d ? 511 : 377}, d);
}
struct Entry {
  string id, role, pin;
  uint32_t seed;
  bool d, failed;
  int hits;
  size_t offset;
};
uint32_t number(const string &s, uint32_t limit) {
  require(!s.empty() && s.size() <= 10, "integer length");
  uint64_t v = 0;
  for (auto ch : s) {
    require(ch >= '0' && ch <= '9', "decimal");
    v = v * 10 + ch - '0';
  }
  require(v <= limit && to_string(v) == s, "integer range or spelling");
  return uint32_t(v);
}
vector<Entry> catalogue(const Bytes &b) {
  // Parse data only. The sole accepted spelling is checked by exact round trip.
  istringstream input(string(b.begin(), b.end()));
  ostringstream out;
  set<string> pins;
  set<pair<bool, uint32_t>> roots;
  vector<Entry> entries;
  size_t start = payload();
  for (int i = 0; i < 20; i++) {
    Entry s{};
    string root, status, hits;
    require(bool(input >> s.id >> root >> s.role >> status >> hits >> s.pin),
            "missing slot");
    s.d = i < 10;
    int n = i % 10 + 1;
    require(s.id ==
                string(s.d ? "D" : "V") + (n < 10 ? "0" : "") + to_string(n),
            "slot order");
    s.seed = number(root, UINT32_MAX);
    require(s.seed && roots.emplace(s.d, s.seed).second, "invalid seed");
    require(s.role == (s.d ? "EMA" : "MASTER"), "role");
    s.failed = status == "FAILED";
    s.offset = start;
    if (s.failed)
      require(hits == "-" && s.pin == "-", "failed slot must have no evidence");
    else {
      require(status == "OK" && s.pin.size() == 64 &&
                  s.pin.find_first_not_of("0123456789abcdef") == string::npos &&
                  pins.insert(s.pin).second,
              "status or digest");
      s.hits = int(number(hits, rows));
      start += length(s.d);
    }
    entries.push_back(s);
    out << s.id << '\t' << s.seed << '\t' << s.role << '\t' << status << '\t'
        << hits << '\t' << s.pin << '\n';
  }
  require(out.str() == string(b.begin(), b.end()),
          "catalogue is not canonical");
  return entries;
}
Bytes extract(const Bytes &pack, const Entry &s) {
  require(!s.failed && s.offset + length(s.d) <= pack.size(), "packet extent");
  Bytes b(pack.begin() + s.offset, pack.begin() + s.offset + length(s.d));
  require(digits::hash(b) == s.pin, "packet identity");
  return b;
}
void validate(const Bytes &pack, const vector<Entry> &entries) {
  require(pack.size() >= payload() &&
              digits::hash(Bytes(pack.begin(), pack.begin() + payload())) ==
                  prefixPin,
          "historical prefix");
  size_t off = 0;
  for (auto s : slots) {
    Weights w({pack.data() + off, s.stored}, s.layout);
    off += 4 * s.stored;
  }
  for (const auto &s : entries) {
    require(s.offset == off, "packet order");
    if (s.failed)
      continue;
    terminal(extract(pack, s), s.d, s.seed);
    off += length(s.d);
  }
  require(off == pack.size(), "extra bytes");
}
Result direct(const Bytes &b, bool d, uint32_t seed, const Bytes &images,
              const Bytes &labels) {
  Network net(terminal(b, d, seed));
  return measure(net, images, labels, d ? 256 : 64);
}
int compare(const Bytes &pack, const vector<Entry> &entries, const Bytes &x,
            const Bytes &y) {
  bool ok = historical(pack, x, y) == 0;
  cout << "slot seed role hits rows ties expected status\n";
  for (int start : {0, 10}) {
    int total = 0, complete = 0;
    for (int i = start; i < start + 10; i++) {
      const auto &s = entries[i];
      cout << s.id << ' ' << s.seed << ' ' << s.role << ' ';
      if (s.failed) {
        cout << "- - - - FAILED\n";
        continue;
      }
      auto r = direct(extract(pack, s), s.d, s.seed, x, y);
      bool equal = r.hits == s.hits;
      ok &= equal;
      cout << r.hits << ' ' << rows << ' ' << r.ties << ' ' << s.hits << ' '
           << (equal ? "match" : "MISMATCH") << '\n';
      total += r.hits;
      ++complete;
    }
    cout << "family " << (start ? "V" : "D") << " " << complete << "/10 ";
    if (complete == 10)
      cout << total << '/' << 10 * rows << " mean " << fixed << setprecision(4)
           << 100. * total / (10 * rows) << "%\n";
    else
      cout << "incomplete, no mean\n";
  }
  cout.flush();
  require(bool(cout), "write error");
  return ok ? 0 : 2;
}

// Extended QMNIST is a separate descriptive check. Only the suffix leaves
// decodeQ. No catalogue hit counts or original MNIST decision rules apply.
constexpr int qTotal = 60000, qBegin = 10000, qRows = qTotal - qBegin;
struct QSource {
  size_t bytes;
  const char *sha256, *blob;
};
constexpr QSource qImages{
    9742279, "43fc22bf7498b8fc98de98369d72f752d0deabc280a43a7bcc364ab19e57b375",
    "d6d267b6ad716da3979256a1115d70bf914ddd58"};
constexpr QSource qLabels{
    526800, "9fbcbe594c3766fdf4f0b15c5165dc0d1e57ac604e01422608bb72c906030d06",
    "6912331afa361c7d7aef917f0d1cdb9946f85481"};

// The upstream object name supplements the independent compressed SHA-256.
string blobName(const Bytes &b) {
  string header = "blob " + to_string(b.size()) + '\0';
  Bytes object(header.begin(), header.end());
  object.insert(object.end(), b.begin(), b.end());
  unsigned char digest[20];
#if defined(__APPLE__) && !defined(USE_OPENSSL)
  require(CC_SHA1(object.data(), CC_LONG(object.size()), digest), "blob name");
#else
  unsigned n = 0;
  require(EVP_Digest(object.data(), object.size(), digest, &n, EVP_sha1(),
                     nullptr) == 1 && n == 20, "blob name");
#endif
  ostringstream out;
  for (auto c : digest)
    out << hex << setfill('0') << setw(2) << unsigned(c);
  return out.str();
}
Bytes qFile(const string &path, const QSource &source) {
  Bytes b = readFile(path, source.bytes, source.sha256);
  require(blobName(b) == source.blob, "QMNIST blob identity");
  return b;
}
Bytes decodeQ(const Bytes &compressed, bool images) {
  const size_t header = images ? 16 : 12, stride = images ? 784 : 32;
  Bytes raw = gunzipExact(compressed, header + stride * qTotal);
  auto be = [&](size_t offset) {
    uint32_t v = 0;
    for (int i = 0; i < 4; ++i)
      v = 256 * v + raw[offset + i];
    return v;
  };
  require(be(4) == qTotal, "QMNIST count");
  if (images) {
    require(be(0) == 0x0803 && be(8) == 28 && be(12) == 28,
            "QMNIST image shape");
    raw.erase(raw.begin(), raw.begin() + header + qBegin * stride);
    return raw;
  }
  require(be(0) == 0x0c02 && be(8) == 8, "QMNIST label shape");
  Bytes y(qRows);
  for (int i = 0; i < qTotal; ++i) {
    // Signed big-endian int32 in column zero. Negative encodings exceed 9.
    auto digit = be(header + stride * i);
    require(digit < 10, "QMNIST class");
    if (i >= qBegin)
      y[i - qBegin] = uint8_t(digit);
  }
  return y;
}

struct QFamily {
  int width, starts, cap;
  int seen = 0, done = 0, misses = 0, hits = 0, worst = -1;
  string worstID{};
  void add(ostream &out, const string &id, uint32_t seed, const string &role,
           const optional<Result> &r) {
    out << width << ' ' << id << ' ' << seed << ' ' << role << ' ' << cap;
    ++seen;
    if (!r) {
      out << " - - - - - FAILED\n";
      return;
    }
    require(r->hits >= 0 && r->hits <= qRows && r->ties >= 0 &&
                r->ties <= qRows && r->top.size() == qRows, "QMNIST result");
    int errors = qRows - r->hits;
    out << ' ' << errors << ' ' << r->hits << ' ' << qRows << ' '
        << 100. * r->hits / qRows << "% " << r->ties
        << (errors <= cap ? " PASS\n" : " MISS\n");
    hits += r->hits;
    ++done;
    misses += errors > cap;
    if (errors > worst) {
      worst = errors;
      worstID = id;
    }
  }
  bool summary(ostream &out) const {
    require(seen == starts, "QMNIST coverage");
    out << "family " << width << " complete " << done << '/' << starts
        << " misses " << misses;
    if (done)
      out << " completed_mean " << hits << '/' << done * qRows << ' '
          << 100. * hits / (done * qRows) << "% worst " << worstID
          << " errors " << worst << " hits " << qRows - worst << '/'
          << qRows << ' ' << 100. * (qRows - worst) / qRows << '%';
    else
      out << " completed_mean - worst -";
    out << ' ' << (done != starts ? "INCOMPLETE" : misses ? "MISS" : "PASS")
        << '\n';
    return done == starts && !misses;
  }
};

// The prefix contains a seventh record, the reconstructed demo. Skip it
// for prediction. Catalogue offsets already include its stored bytes.
template <class Run>
int reportQ(ostream &out, const Bytes &pack, const vector<Entry> &entries,
            Run run) {
  require(pack.size() >= payload() && entries.size() == 20, "QMNIST roster");
  ostringstream log;
  log << fixed << setprecision(4)
      << "QMNIST rows 10000..59999, one view, scalar FP32. Last-bit "
         "differences from native kernels may change close decisions.\n"
      << "width slot seed role error_cap errors hits rows accuracy ties status\n";
  bool pass = true;
  size_t offset = 0;
  for (int group : {0, 3}) {
    QFamily f{group == 0 ? 578 : 499, 3, group == 0 ? 500 : 1000};
    for (int j = 0; j < 3; ++j) {
      auto s = slots[group + j];
      require(s.layout == (group == 0 ? Full578 : Full499) &&
                  s.seed == j && s.trained == f.width && s.stored == f.width,
              "QMNIST historical order");
      Weights w({pack.data() + offset, s.stored}, s.layout);
      f.add(log, "H" + to_string(f.width) + "-" + to_string(j), j, "EMA",
            run(w, 256));
      offset += 4 * s.stored;
    }
    if (!f.summary(log))
      pass = false;
  }
  for (int group : {0, 10}) {
    QFamily f{group == 0 ? 511 : 377, 10, group == 0 ? 500 : 1000};
    for (int j = group; j < group + 10; ++j) {
      const auto &s = entries[j];
      require(s.d == (group == 0), "QMNIST family");
      optional<Result> result;
      if (!s.failed)
        result = run(terminal(extract(pack, s), s.d, s.seed), s.d ? 256 : 64);
      f.add(log, s.id, s.seed, s.role, result);
    }
    if (!f.summary(log))
      pass = false;
  }
  out << log.str() << flush;
  require(bool(out), "write error");
  return pass ? 0 : 2;
}
int qmnist(const Bytes &pack, const vector<Entry> &entries,
           const string &images, const string &labels) {
  auto x = decodeQ(qFile(images, qImages), true);
  auto y = decodeQ(qFile(labels, qLabels), false);
  return reportQ(cout, pack, entries, [&](const Weights &w, int batch) {
    return measure(Network(w), x, y, batch, qRows);
  });
}
} // namespace digits

int main(int argc, char **argv) try {
  using namespace digits;
  require(argc == 4 || argc == 5,
          "usage: evaluator DIRECTORY IMAGES.gz LABELS.gz [EXPORT]");
  const string base = string(argv[1]) + "/";
  Bytes pack;
  vector<Entry> entries;
  optional<Ordinary> ordinary;
  const bool extended = string(argv[2]) == "--qmnist";
  if (extended) {
    require(argc == 5 && !getenv("I137_SHA256"),
            "--qmnist requires two archives and no user export or I137_SHA256");
    require(strlen(cataloguePin) == 64 && strlen(bundlePin) == 64,
            "QMNIST requires a bound catalogue and weight bundle");
  }
  if (argc == 4 || extended) {
    entries =
        catalogue(readFile(base + "catalogue.tsv", 4096, cataloguePin, false));
    pack = readFile(base + "weights.bin", 51088, bundlePin, false);
    validate(pack, entries);
    if (extended)
      return qmnist(pack, entries, argv[3], argv[4]);
  } else {
    pack = readFile(argv[4], 2076, "", false);
    require(pack.size() == 2076 || pack.size() == 1536, "export length");
    bool isOrdinary = word(pack, 0) == Ordinary::tag;
    // Optional receipt pin also prevents substituting a valid D or V export.
    if (const char *pin = getenv("I137_SHA256"))
      require(isOrdinary && digits::hash(pack) == pin, "I137 receipt digest");
    if (isOrdinary)
      ordinary.emplace(pack);
    else
      terminal(pack, pack.size() == 2076, word(pack, 2));
  }
  auto x = decode(readFile(argv[2], 1648877, xPin), true);
  auto y = decode(readFile(argv[3], 4542, yPin), false);
  if (argc == 4)
    return compare(pack, entries, x, y);
  if (ordinary) {
    auto r = measure(*ordinary, x, y, 256);
    cout << "local 511 I137 (role unverified) hits " << r.hits << '/' << rows
         << " ties " << r.ties << " sha256 " << digits::hash(pack) << endl;
    require(bool(cout), "write error");
    return 0;
  }
  bool d = pack.size() == 2076;
  auto r = direct(pack, d, word(pack, 2), x, y);
  cout << "local " << (d ? "511 D438 (role unverified)" : "377 master") << " hits " << r.hits
       << '/' << rows << " ties " << r.ties << " sha256 " << digits::hash(pack)
       << endl;
  require(bool(cout), "write error");
  return 0;
} catch (const std::exception &e) {
  std::cerr << "Evaluation refused: " << e.what() << '\n';
  return 1;
}
