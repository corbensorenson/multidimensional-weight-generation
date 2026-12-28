// c++ -std=c++17 hypercube.cpp -o hypercube && ./hypercube
#include <array>
#include <cstdio>
#include <stdexcept>
#include <vector>

using Row = std::array<double, 3>;

struct Hypercube {
    Row A{1, 2, 3}, B{10, 20, 30}, C{100, 200, 300};
    static constexpr int defined = 3 * 3 * 3;
};

enum class Policy { Discard, LastRow, Full };

struct Reader {
    Policy policy;
    const char* name;
    std::vector<Row> cache;
    int last = -1;
    int computed = 0;
    int outer_reads = 0;

    Reader(Policy policy, const char* name) : policy(policy), name(name) {}

    // W(i,j,k) = A[i] + B[j] + C[k]. Addresses start at 1.
    // Read A and C once each, then one B entry per output.
    Row generate(const Hypercube& h, int i, int k) {
        const double a = h.A.at(i - 1), c = h.C.at(k - 1);
        outer_reads += 2;
        Row row{};
        for (int j = 0; j < 3; ++j) {
            row[j] = a + h.B[j] + c;
            ++outer_reads;
            ++computed;
        }
        return row;
    }

    Row read(const Hypercube& h, int i, int k) {
        if (i < 1 || i > 3 || k < 1 || k > 3)
            throw std::out_of_range("row or slice");
        const int key = 3 * (k - 1) + (i - 1);
        if (policy == Policy::Discard)
            return generate(h, i, k);

        if (policy == Policy::LastRow) {
            if (last != key) {
                cache.assign(1, generate(h, i, k));
                last = key;
            }
            return cache.front();
        }

        // On the first request, fill all nine rows in slice order.
        if (cache.empty()) {
            cache.reserve(9);
            for (int slice = 1; slice <= 3; ++slice)
                for (int row = 1; row <= 3; ++row)
                    cache.push_back(generate(h, row, slice));
        }
        return cache.at(key);
    }

    int retained() const { return 3 * static_cast<int>(cache.size()); }

    void invalidate() {
        const int old = retained();
        cache.clear();
        last = -1;
        std::printf("  %-12s retained %d -> %d\n", name, old, retained());
    }
};

int main() {
    Hypercube h;
    Reader readers[] = {
        {Policy::Discard, "Just-in-time"},
        {Policy::LastRow, "One row"},
        {Policy::Full, "Full cache"}
    };
    std::printf("A = [1, 2, 3]   B = [10, 20, 30]   C = [100, 200, 300]\n");
    std::printf("9 outer values define %d inner weights. W(i,j,k) = A[i] + B[j] + C[k].\n",
                Hypercube::defined);
    std::puts("Just-in-time discards each row. The other two readers keep a cache.");
    std::puts("Generation totals are cumulative. One row reads 5 outer values.");
    std::puts("A full expansion makes 9 rows, so it counts 45 logical outer reads.\n");

    // Returned rows are temporary. Only weights available to a later read count as retained.
    auto compare = [&](const char* event, Row expected) {
        std::printf("%-12s  %-15s  %8s  %8s  %11s\n", event, "W(2,:,1)",
                    "computed", "retained", "outer reads");
        double prediction = 0;
        for (auto& reader : readers) {
            const Row row = reader.read(h, 2, 1);
            if (row != expected)
                throw std::logic_error("incorrect or stale row");
            std::printf("%-12s  [%g, %g, %g]  %8d  %8d  %11d\n", reader.name,
                        row[0], row[1], row[2], reader.computed, reader.retained(),
                        reader.outer_reads);
            prediction = row[2];
        }
        return prediction;
    };

    compare("First read", {112, 122, 132});
    const double prediction = compare("Second read", {112, 122, 132});

    // One training example. All readers agree, so use its loss just once.
    const double target = 135;
    const double error = prediction - target;
    const double loss = 0.5 * error * error;
    std::printf("\nW(2,3,1) = %g, target = %g, half squared loss = %g\n",
                prediction, target, loss);

    // Each selected entry enters the sum with derivative 1.
    const double dA2 = error, dB3 = error, dC1 = error;
    std::printf("Gradients   A[2] = %g   B[3] = %g   C[1] = %g\n", dA2, dB3, dC1);

    // Coordinate descent deliberately holds B and C fixed for this step.
    const double step = 1;
    const double before = h.A[1];
    h.A[1] -= step * dA2;
    std::printf("Step %g on A[2] alone   %g -> %g. B and C stay fixed.\n",
                step, before, h.A[1]);
    std::puts("Nine weights change across three slices. Clear all caches.");
    for (auto& reader : readers)
        reader.invalidate();

    const double after = compare("After step", {115, 125, 135});
    std::printf("All three agree. Final half squared loss = %g\n",
                0.5 * (after - target) * (after - target));
    return 0;
}
