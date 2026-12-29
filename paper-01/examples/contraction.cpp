// c++ -std=c++17 contraction.cpp -o contraction && ./contraction
#include <cstdio>
#include <cstdlib>

struct Term { int A[3][2], B[2][3]; };
using Factors = Term[2];
constexpr int X[2][3] = {{2,-1,3}, {1,2,-2}};       // input blocks
constexpr int G[3][2] = {{1,2}, {-1,3}, {2,-2}};    // L = sum(G * Y) elementwise

int weight(const Factors& f, int i, int u, int j, int v) {
    int w = 0;
    for (const auto& t : f) w += t.A[i][j] * t.B[u][v];
    return w;
}

struct Result {
    int Y[3][2]{};
    Factors grad{};
    int loss() const {
        int sum = 0;
        for (int i=0; i<3; ++i) for (int u=0; u<2; ++u) sum += G[i][u]*Y[i][u];
        return sum;
    }
};

// For each term Y += A X B^T. Stream one entry of X B^T and its adjoint.
Result contract(const Factors& f) {
    Result out;
    for (int r=0; r<2; ++r) {
        const auto& t = f[r];
        auto& d = out.grad[r];
        for (int j=0; j<2; ++j) for (int u=0; u<2; ++u) {
            int z = 0, dz = 0;
            for (int v=0; v<3; ++v) z += X[j][v] * t.B[u][v];
            for (int i=0; i<3; ++i) {
                out.Y[i][u] += t.A[i][j] * z;
                d.A[i][j] += G[i][u] * z;
                dz += t.A[i][j] * G[i][u];
            }
            for (int v=0; v<3; ++v) d.B[u][v] += dz * X[j][v];
        }
    }
    return out;
}

void check(bool ok) { if (!ok) { std::puts("Mismatch"); std::exit(1); } }

int main() {
    Factors f = {
        {{{1,2},{-1,3},{2,-2}}, {{1,-2,3},{2,1,-1}}},
        {{{2,-1},{1,2},{-3,1}}, {{-2,1,1},{1,3,2}}}
    };
    // Zero-based. Block (1,1) is 3 B0 + 2 B1. Request its top right entry.
    int w = weight(f,1,0,1,2);
    std::printf("W[(1,0),(1,2)] = 3*3 + 2*1 = %d\n", w);
    check(w == 11);
    const Result direct = contract(f);

    // Independent layout by hand, in 2 x 3 blocks. Only the checks need W.
    constexpr int blocks[6][6] = {
        {-3, 0, 5,    4,-5, 5}, { 4, 7, 3,    3,-1,-4},
        {-3, 3,-2,   -1,-4,11}, {-1, 2, 3,    8, 9, 1},
        { 8,-7, 3,   -4, 5,-5}, { 1,-7,-8,   -3, 1, 4}
    };
    int W[6][6];
    for (int p=0; p<6; ++p) for (int q=0; q<6; ++q) {
        W[p][q] = weight(f,p/2,p%2,q/3,q%3);
        check(W[p][q] == blocks[p][q]);
    }
    Result dense;
    for (int p=0; p<6; ++p) for (int q=0; q<6; ++q) {
        int i=p/2, u=p%2, j=q/3, v=q%3;
        dense.Y[i][u] += W[p][q] * X[j][v];
        int dw = G[i][u] * X[j][v];
        for (int r=0; r<2; ++r) {
            dense.grad[r].A[i][j] += dw * f[r].B[u][v];
            dense.grad[r].B[u][v] += dw * f[r].A[i][j];
        }
    }
    std::printf("Y (expanded = contracted)");
    for (int i=0; i<3; ++i) for (int u=0; u<2; ++u) {
        check(dense.Y[i][u] == direct.Y[i][u]);
        std::printf(" %d", direct.Y[i][u]);
    }
    check(direct.loss() == 308);
    std::printf("\nL = %d\n", direct.loss());

    // L is affine in any one factor entry. A unit change gives its exact
    // derivative without indexing W or using either backward calculation.
    auto verify = [&](int& entry, int expanded, int contracted) {
        ++entry;
        int delta = contract(f).loss() - direct.loss();
        --entry;
        check(delta == expanded && delta == contracted);
        std::printf(" %d", delta);
    };
    for (int r=0; r<2; ++r) {
        const auto& a = dense.grad[r];
        const auto& b = direct.grad[r];
        std::printf("dA%d (3x2)", r);
        for (int i=0; i<3; ++i) for (int j=0; j<2; ++j)
            verify(f[r].A[i][j], a.A[i][j], b.A[i][j]);
        std::printf("\ndB%d (2x3)", r);
        for (int u=0; u<2; ++u) for (int v=0; v<3; ++v)
            verify(f[r].B[u][v], a.B[u][v], b.B[u][v]);
        std::puts("");
    }
    std::puts("24 factor values define W (6x6). Direct uses no W and two scalars z, dz.");
    std::puts("Both return Y (6) and factor gradients (24). All checks passed.");
}
