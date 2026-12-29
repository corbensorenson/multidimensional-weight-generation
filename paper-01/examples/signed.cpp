// A single generated weight from nine outer values. C++17, no input files.
// Anchor IDs in row-major order:    0 1 2
//                                  3 4 5
//                                  6 7 8
#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <set>
#include <utility>

using Row = std::array<int, 9>;

struct Site {
    Row distance2, rank, magnitude, coefficient;
};

// Compare centers using integer units of 1/(6*side) of the image width.
// One anchor spacing is 2*side units. Ties go to the smaller anchor ID.
Site weights(int side, int row, int col) {
    Site site{};
    std::array<std::pair<int, int>, 9> nearest{};
    for (int id = 0; id < 9; ++id) {
        int dy = 3 * (2*row + 1) - side * (2*(id/3) + 1);
        int dx = 3 * (2*col + 1) - side * (2*(id%3) + 1);
        site.distance2[id] = dy*dy + dx*dx;
        nearest[id] = {site.distance2[id], id};
    }
    std::sort(nearest.begin(), nearest.end());  // distance first, then ID
    for (int r = 0; r < 9; ++r) {
        auto [d2, id] = nearest[r];
        site.rank[id] = r;
        site.magnitude[id] = 9 - r;
        // Negative only beyond squared distance 5/4 in anchor spacings.
        site.coefficient[id] = d2 <= 5*side*side ? 9-r : -(9-r);
    }
    return site;
}

void show(const char* label, const Row& values) {
    std::cout << label;
    for (int x : values) std::cout << ' ' << x;
    std::cout << '\n';
}

int main() {
    // Raw T51 coefficients. The later neural head divides each coefficient
    // column by its RMS across sites. That normalization is omitted here.
    const Row u{1,2,3,4,5,6,7,8,9};
    const Site s = weights(8, 3, 3);
    std::cout << "8x8 site (3,3), zero-based. Ties use lower anchor ID.\n"
              << "Raw T51 coefficients. Later column RMS normalization is omitted.\n"
              << "Squared distances above 320 flip the sign.\n";
    show("Anchor ID: ", Row{0,1,2,3,4,5,6,7,8});
    show("Distance2: ", s.distance2);
    show("Rank:      ", s.rank);
    show("Unsigned:  ", s.magnitude);
    show("Signed:    ", s.coefficient);
    show("Outer u:   ", u);
    std::cout << "Unsigned dot u = "
              << std::inner_product(u.begin(), u.end(), s.magnitude.begin(), 0)
              << "\nSigned dot u = ";
    int sum = 0;
    for (int i = 0; i < 9; ++i) {
        int c = s.coefficient[i];
        if (i) std::cout << (c < 0 ? " - " : " + ");
        else if (c < 0) std::cout << '-';
        std::cout << s.magnitude[i] << '*' << u[i];
        sum += c * u[i];
    }
    std::cout << " = " << sum << "\n\nDistinct raw coefficient rows\n";
    for (int side : {8, 28}) {
        std::set<Row> plain, signed_rows;  // Census only, unnecessary for one weight.
        for (int y = 0; y < side; ++y) {
            for (int x = 0; x < side; ++x) {
                const Site p = weights(side, y, x);
                plain.insert(p.magnitude);
                signed_rows.insert(p.coefficient);
            }
        }
        std::cout << side << 'x' << side << ": " << plain.size()
                  << " unsigned, " << signed_rows.size() << " signed\n";
    }
}
