#pragma once
#include "model.hpp"
#include <numeric>
#include <string>
#include <utility>

namespace digit {
constexpr int fitRows = 55000, side = 28, area = side * side;
constexpr int augmentedSteps = 120 * 214, rawSteps = 32768, pairingSteps = 8192;
constexpr int viewCount = 9, rawBatch = 64, augmentedBatch = 256;
constexpr int batchesPerShuffle = fitRows / rawBatch;
constexpr double pi = 0x1.921fb54442d18p+1;

struct Recipe {
    Shape shape;
    int steps, batch;
    uint32_t seed;
    bool augmented() const { return shape.p == 511; }
    bool historical() const { return steps == pairingSteps; }
    Recipe(int count, uint32_t root, bool comparison = false, Pairing pairing = Pairing::aligned)
        : shape(count, pairing), steps(comparison     ? pairingSteps
                                       : count == 511 ? augmentedSteps
                                                      : rawSteps),
          batch(count == 511 ? augmentedBatch : rawBatch), seed(root) {
        need(root != 0, "seed must be positive");
        need(!comparison || count == 377, "pairing requires model 377");
        need(comparison || pairing == Pairing::aligned, "controls require the historical protocol");
    }
};

// Rejection sampling and keyed transforms use the same SplitMix64 finalizer.
constexpr uint64_t increment = 0x9e3779b97f4a7c15ULL;
inline uint64_t mix64(uint64_t z) {
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}
struct Sampler {
    // Stream separation constants from the replacement and epoch samplers.
    static constexpr uint64_t replacementTag = 0x4233380000000000ULL;
    static constexpr uint32_t shuffleTag = 0x15ba7cu, epochStride = 0x9e3779b9u;
    uint64_t stream;
    vector<int> order;
    int epoch = 0;
    explicit Sampler(uint32_t root) : stream(replacementTag ^ root), order(fitRows) {}
    void draw(const Recipe &r, int step, int *indices) {
        need(step >= 0 && step < r.steps, "draw past schedule");
        if (r.augmented()) {
            constexpr uint64_t extent = viewCount * fitRows;
            for (int i = 0; i < r.batch; i++) {
                uint64_t z;
                do {
                    z = mix64(stream += increment);
                } while (z < (-extent) % extent);
                indices[i] = int(z % extent);
            }
        } else {
            const int nextEpoch = step / batchesPerShuffle + 1;
            if (epoch != nextEpoch) {
                epoch = nextEpoch;
                std::iota(order.begin(), order.end(), 0);
                Random rng{r.seed ^ shuffleTag ^ (epochStride * unsigned(epoch))};
                for (int n = fitRows; n > 1; n--)
                    std::swap(order[n - 1], order[rng.next() % n]);
            }
            std::copy_n(order.begin() + (step % batchesPerShuffle) * rawBatch, rawBatch, indices);
        }
    }
};

// The original 511 augmentation bank is addressed by (original row, view).
// View zero is raw. For views 1..8 choose rotation in millidegrees,
// scale in millionths and translation in 1/65536 pixels. Zero-pad the edges.
inline void transform(const uint8_t *src, int row, int view, float *dst) {
    if (!view) {
        for (int i = 0; i < area; i++)
            dst[i] = src[i] / 255.f;
        return;
    }
    constexpr uint64_t viewKey = 1234;
    constexpr int drawsPerView = 4;
    uint64_t key = viewKey + increment * (1 + drawsPerView * (viewCount * row + view));
    auto pick = [&](int lo, int hi) {
        uint64_t u = mix64(key) >> 32;
        key += increment;
        return lo + int((u * uint64_t(hi - lo + 1)) >> 32);
    };
    // Unit is twice the transform precision because the center is at 13.5.
    constexpr int half = 1 << 16, unit = 2 * half;
    double angle = pick(-10000, 10000) * (pi / 180000.);
    double scale = pick(900000, 1100000) / 1e6;
    int a = int(std::round(std::cos(angle) / scale * half));
    int b = int(std::round(std::sin(angle) / scale * half));
    int x0 = (side - 1) * half + 2 * pick(-unit, unit);
    int y0 = (side - 1) * half + 2 * pick(-unit, unit);
    auto sample = [&](int x, int y) -> int64_t {
        return unsigned(x) < side && unsigned(y) < side ? src[side * y + x] : 0;
    };
    for (int j = 0; j < side; j++) {
        int x = x0 - 27 * a - (2 * j - 27) * b, y = y0 - 27 * b + (2 * j - 27) * a;
        for (int i = 0; i < side; i++, x += 2 * a, y += 2 * b) {
            // Shift before integer division to obtain floor for negative positions.
            int l = (x + 16 * unit) / unit - 16, h = (y + 16 * unit) / unit - 16;
            int fx = x - l * unit, fy = y - h * unit;
            int64_t p = sample(l, h) * (unit - fx) + sample(l + 1, h) * fx;
            int64_t q = sample(l, h + 1) * (unit - fx) + sample(l + 1, h + 1) * fx;
            constexpr int64_t denom = int64_t(unit) * unit;
            int64_t sum = p * (unit - fy) + q * fy, whole = sum / denom;
            // Round ties to even before the FP32 normalization.
            dst[j * side + i] = float(whole + (sum % denom + (whole & 1) > denom / 2)) / 255.f;
        }
    }
}

struct Cycle {
    double rate, beta;
    Cycle(int step, int total) {
        need(step >= 0 && step < total, "outside learning schedule");
        // One cosine cycle. The rise spans 15% and beta moves in reverse.
        const double turn = .15 * total - 1;
        bool rising = step <= turn;
        double angle = rising ? pi * step / turn : pi * (step - turn) / (total - 1 - turn);
        double fraction = .5 + (rising ? -.5 : .5) * std::cos(angle);
        constexpr double peak = .03;
        double low = rising ? peak / 25 : peak / 25000;
        rate = low + (peak - low) * fraction;
        beta = .95 - .1 * fraction;
    }
};

using Values = vector<float>;
struct State {
    int step = 0;
    Values master, m, v, ema;
    explicit State(const Recipe &r)
        : master(initial<float>(r.shape, r.seed)), m(r.shape.p), v(r.shape.p),
          ema(r.augmented() ? master : Values{}) {}
    void update(const Recipe &r, const Values &gradient) {
        need(gradient.size() == master.size(), "gradient shape");
        Cycle clock(step, r.steps);
        double scale = 1;
        if (r.augmented()) {
            double sq = 0;
            for (float d : gradient)
                sq += double(d) * d;
            need(std::isfinite(sq), "gradient norm");
            scale = std::min(1., 1. / (std::sqrt(sq) + 1e-6));
        }
        // The bias correction uses this update's beta raised to the step.
        double beta = clock.beta, d1 = 1 - std::pow(beta, step + 1),
               d2 = 1 - std::pow(.999, step + 1);
        double decay = std::min(.999, (2. + step) / (11. + step));
        for (size_t j = 0; j < master.size(); j++) {
            double g = gradient[j] * scale;
            m[j] = float(beta * m[j] + (1 - beta) * g);
            v[j] = float(.999 * v[j] + .001 * g * g);
            master[j] = float(master[j] - clock.rate * (m[j] / d1) / (std::sqrt(v[j] / d2) + 1e-8));
            if (r.augmented())
                ema[j] = float(decay * ema[j] + (1 - decay) * master[j]);
            need(std::isfinite(m[j]) && std::isfinite(v[j]) && std::isfinite(master[j]),
                 "nonfinite Adam state");
        }
        ++step;
    }
};

struct Data {
    std::string images, labels;
};
struct Trainer {
    Recipe recipe;
    State state;
    Sampler sampler;
    Engine<float> engine;
    Values pixels;
    vector<int> ids, targets;
    explicit Trainer(Recipe r)
        : recipe(r), state(r), sampler(r.seed), engine(r.shape, r.batch), pixels(r.batch * area),
          ids(r.batch), targets(r.batch) {}
    double advance(const Data &data) {
        need(data.images.size() == fitRows * area && data.labels.size() == fitRows,
             "invalid fitting prefix");
        sampler.draw(recipe, state.step, ids.data());
        for (int i = 0; i < recipe.batch; i++) {
            int row = ids[i] % fitRows, view = ids[i] / fitRows;
            targets[i] = uint8_t(data.labels[row]);
            transform(reinterpret_cast<const uint8_t *>(data.images.data()) + row * area, row, view,
                      pixels.data() + i * area);
        }
        engine.load(state.master);
        double loss = engine.batch(state.master, pixels.data(), targets.data(), recipe.batch, true);
        need(std::isfinite(loss), "nonfinite objective");
        state.update(recipe, engine.g);
        return loss;
    }
};
} // namespace digit
