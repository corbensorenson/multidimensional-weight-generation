// Arithmetic on archived counts. One paired observation per series, not per start.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <initializer_list>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
using namespace std;
using Key = pair<int, string>;   // panel, arm or contrast
using Sample = vector<double>;
using Table = map<Key, Sample>;
using Totals = array<long long, 6>;
Table differences, prefixes;
map<Key, Totals> retained;
map<Key, array<double, 11>> live;

void check(bool ok, const string &what) {
    if (!ok) throw runtime_error(what);
}
int sizeOfPanel(int p) { return p < 2 ? 3072 : 256; }
double percent(int hits, int n) {
    check(n > 0 && hits >= 0 && hits <= n, "invalid rate");
    return 100.0 * hits / n;
}

class Input {
    string name;
    ifstream in;
    int line = 0;
public:
    explicit Input(const string &file) : name(file), in(file) {
        check(in.good(), "cannot open " + name);
        string header;
        check(bool(getline(in, header)) && header.size() > 0, "missing header in " + name);
        ++line;
    }
    string where() const { return name + " line " + to_string(line); }
    istringstream next() {
        string s;
        ++line;
        check(bool(getline(in, s)), where());
        return istringstream(s);
    }
    void end() {
        check(in.peek() == EOF && !in.bad(), "extra rows or read error in " + name);
    }
    template<size_t N>
    array<int, N> counts(int panel, int series, const string &arm) {
        auto row = next();
        int p, id, starts;
        string code;
        if (!(row >> p >> id >> code >> starts) || p != panel || id != series ||
            code != arm || starts != 8) throw runtime_error("unexpected key at " + where());
        array<int, N> values{};
        for (int &x : values) {
            if (!(row >> x) || x < 0 || x > 100000000)
                throw runtime_error("invalid count at " + where());
        }
        check(row.eof(), where());
        return values;
    }
};

// Per series, check the four contributing games against the pooled TX rows.
// A common prefix has the same number of untried queries for every arm.
void transfer(Input &input, int p, int id) {
    const string names = "DFGHJNRUY";
    map<char, array<int, 12>> sums;
    for (char depth : string("4567X")) {
        map<char, array<int, 12>> block;
        int n = depth == 'X' ? 32 : 8;
        for (char arm : names) {
            auto a = input.counts<12>(p, id, string("T") + depth + arm);
            auto &total = sums[arm];
            if (depth == 'X') check(total == a, "pooled counts differ from games 5-8");
            else for (int i = 0; i < 12; ++i) total[i] += a[i];
            block.emplace(arm, a);
        }
        const auto &g = block.at('G');
        check(g == block.at('N'), "ordinary map counts differ");
        for (const auto &[arm, a] : block) {
            check(a[0] == g[0] && a[0] <= n && a[0] <= a[1] &&
                  a[3] == g[3] && a[3] >= n && a[3] <= 16*n &&
                  a[2] <= a[3] && a[2] <= a[1] && a[1]-a[2] <= 16*n-a[3],
                  "inconsistent live counts");
            int j = 4, last = 32*n;
            for (int k : {1, 4, 8, 16}) {
                int queries = a[j+1];
                check(queries == g[j+1] && queries >= (32-k)*n &&
                      queries <= min(last, 31*n) && a[j] <= queries,
                      "inconsistent unseen counts");
                last = queries;
                j += 2;
            }
        }
    }
    for (const auto &entry : sums) {
        const auto &a = entry.second;
        string stem = string("TX") + entry.first + "_";
        auto add = [&](const string &name, double value) {
            prefixes[{p, stem + name}].push_back(value);
        };
        auto contrast = [&](const string &name, int j, int n) {
            double value = percent(a[j], n);
            add(name, value);
            differences[{p, stem + name}].push_back(percent(sums.at('G')[j], n) - value);
        };
        add("first", percent(a[0], 32));
        contrast("early", 1, 512);
        add("newLive", percent(a[2], a[3]));
        if (a[3] < 512) add("repeatLive", percent(a[1]-a[2], 512-a[3]));
        int j = 4;
        for (int k : {1, 4, 8, 16}) {
            contrast("u" + to_string(k), j, a[j+1]);
            add("den" + to_string(k), a[j+1]);
            j += 2;
        }
    }
}

// Counts are sums over eight starts. Convert to within-series rates first.
void players(Input &input, int p, int id) {
    enum Field { Early, Full, First, Return, CPU, Miss, Before, After, Broken,
                 Repair, Ever, Rare, RareLoss, Bytes, Evicted, Fields };
    map<string, array<int, Fields>> rows;
    int games = p < 2 ? 8 : 32;
    int targets = (games-4)*8, old = (games-1)*8;
    for (string arm : {"BG","CF","CG","CN","PD","PF","PG","PH","PK","PL",
                       "PN","PR","PW","PY","Plarge","Psmall"}) {
        bool capped = arm[0] == 'C';
        if (p >= 2 && capped) continue;
        auto a = input.counts<Fields>(p, id, arm);
        check(a[Full] >= a[Early] && a[Full]-a[Early] <= 48*targets &&
              a[Miss] == 0 && a[Bytes] > 0 && a[CPU] > 0, "live counts");
        if (capped) {
            check(!a[First] && !a[Return] && !a[Before] && !a[After], "capped inspection");
        } else {
            check(a[First] <= a[Return] && a[Return]-a[First] <= 63*old &&
                  a[Before] <= 32*old && a[After] <= 32*old &&
                  a[Before]+a[Repair] == a[After]+a[Broken] &&
                  a[Repair] <= 32*old-a[Before] && a[Ever] <= a[Before] &&
                  a[Broken] <= a[Ever] && a[Rare] <= a[Before] &&
                  a[RareLoss] <= a[Broken], "old-answer accounting");
        }
        rows.emplace(arm, a);
    }
    if (p < 2) {
        for (string stage : {"P","C"}) {
            const auto &g = rows.at(stage+"G"), &n = rows.at(stage+"N");
            check(equal(g.begin(), g.begin()+4, n.begin()) &&
                  equal(g.begin()+Before, g.begin()+Bytes, n.begin()+Before),
                  "ordinary live counts differ");
            check(g[Bytes] == 5405*8 && n[Bytes] == 9501*8, "recorded state size");
        }
        check(rows.at("PW")[Bytes] == 13597*8 &&
              2*rows.at("PG")[Bytes] <= rows.at("PW")[Bytes], "wide state size");
    }
    for (const auto &entry : rows) {
        const auto &arm = entry.first;
        const auto &a = entry.second;
        const bool capped = arm[0] == 'C';
        auto &s = live[{p, arm}];
        s[0] += percent(a[Early], 16*targets);
        s[1] += percent(a[Full], 64*targets);
        if (!capped) {
            s[2] += percent(a[First], old);
            s[3] += percent(a[Return], 64*old);
            s[4] += percent(a[Broken], a[Before]);
            s[5] += percent(a[Ever], a[Before]);
            s[6] += percent(a[RareLoss], a[Rare]);
        }
        s[7] += a[CPU]/8.0;
        s[8] += a[Miss]/8.0;
        s[9] += a[Bytes]/8.0;
        s[10] += a[Evicted]/8.0;
        if (arm == "Plarge") continue; // reported as a level only
        const auto &g = rows.at(arm.substr(0,1)+"G");
        auto add = [&](const string &name, double value) {
            differences[{p, arm+"_"+name}].push_back(value);
        };
        add("early", percent(g[Early], 16*targets)-percent(a[Early], 16*targets));
        add("full", percent(g[Full], 64*targets)-percent(a[Full], 64*targets));
        if (arm[0] == 'P')
            add("ret", percent(g[Return], 64*old)-percent(a[Return], 64*old));
        if (arm == "PG" || arm == "BG" || arm == "PL" || arm == "Psmall") {
            add("gross", percent(a[Broken], a[Before]));
            add("lost", percent(a[Before], 32*old)-percent(a[After], 32*old));
        }
        if (!capped) {
            auto &r = retained[{p, arm}];
            for (int j = 0; j < 6; ++j) r[j] += a[Before+j];
            prefixes[{p, arm+"_firstReturn"}].push_back(percent(a[First], old));
        }
    }
}

void readEvidence(const string &tmp) {
    Input maps(tmp + "/maps.tsv"), plays(tmp + "/players.tsv");
    ifstream roster("roster.txt");
    string line;
    map<int, set<int>> seen;
    int blocks = 0;
    while (getline(roster, line)) {
        istringstream row(line);
        int q, p, starts, id;
        if (!(row >> q >> p >> starts) || q != ++blocks || p < 0 || p > 9 || starts != 8)
            throw runtime_error("roster header");
        int width = 0;
        while (row >> id) {
            check(id >= 0 && seen[p].insert(id).second, "duplicate series");
            transfer(maps, p, id);
            players(plays, p, id);
            ++width;
        }
        check(row.eof() && width > 0, "roster entries");
    }
    check(roster.eof() && blocks == 369, "roster length");
    for (int p = 0; p < 10; ++p)
        check(int(seen[p].size()) == sizeOfPanel(p), "panel size");
    maps.end();
    plays.end();
}

double mean(const Sample &v) {
    return double(accumulate(v.begin(), v.end(), 0.0L) / v.size());
}

// The original paired bounds use 4 SE. For all-zero differences retain
// the finite-sample allowance for a possible unseen nonzero series.
array<double, 10> estimate(const Sample &v) {
    double m = mean(v), n = double(v.size());
    auto [lo, hi] = minmax_element(v.begin(), v.end());
    long double ss = 0;
    int positive = 0;
    for (double x : v) {
        ss += (x-m)*(x-m);
        if (x > 0) ++positive;
    }
    double se = sqrt(double(ss / (n*(n-1))));
    double half = (v.size() == 3072 ? 1.962 : 1.970) * se;
    double adj = (*lo == 0 && *hi == 0) ? -100*expm1(log(.05/128)/n) : 4*se;
    return {m, m-half, m+half, m-adj, m+adj, *lo, *hi,
            (n*m-*hi)/(n-1), (n*m-*lo)/(n-1), double(positive)};
}

// Compare rows in the exact key order, even when two values happen to tie.
void number(istringstream &r, double expected, const Input &in, double tol = 1e-7) {
    double got;
    if (!(r >> got) || !isfinite(got) || !(abs(got-expected) <= tol))
        throw runtime_error("numeric mismatch at " + in.where());
}
istringstream keyed(Input &in, const Key &key, int n) {
    auto r = in.next();
    int p;
    string arm;
    if (!(r >> p >> arm) || key != Key(p,arm)) throw runtime_error("key at " + in.where());
    if (n) number(r, n, in, 0);
    return r;
}
void checkTables() {
    check(live.size() == 136 && retained.size() == 120 &&
          differences.size() == 892 && prefixes.size() == 1200, "table lengths");
    Input raw("retained.tsv"), rates("prefix.tsv"), arms("live-means.tsv"), bounds("bounds.tsv");
    for (const auto &[key, total] : retained) {
        auto r = keyed(raw, key, 0);
        for (auto x : total) number(r, double(x), raw, 0);
        check(r.eof(), raw.where());
    }
    raw.end();
    for (const auto &[key, v] : prefixes) {
        auto r = keyed(rates, key, int(v.size()));
        number(r, mean(v), rates);
        auto [lo, hi] = minmax_element(v.begin(), v.end());
        number(r, *lo, rates);
        number(r, *hi, rates);
        check(r.eof(), rates.where());
    }
    rates.end();
    for (const auto &[key, sums] : live) {
        int n = sizeOfPanel(key.first);
        auto r = keyed(arms, key, n);
        for (int j = 0; j < int(sums.size()); ++j) {
            if (key.second[0] == 'C' && j >= 2 && j <= 6) {
                string token;
                check(bool(r >> token) && token == "NA", arms.where());
            } else {
                // Mean CPU and byte totals were printed to 12 significant digits.
                number(r, sums[j]/n, arms, j == 7 || j == 9 ? 1e-6 : 1e-7);
            }
        }
        check(r.eof(), arms.where());
    }
    arms.end();
    for (const auto &[key, v] : differences) {
        check(int(v.size()) == sizeOfPanel(key.first), "paired sample size");
        auto r = keyed(bounds, key, int(v.size()));
        for (double x : estimate(v)) number(r, x, bounds);
        check(r.eof(), bounds.where());
    }
    bounds.end();
}

void checkDecisions() {
    map<string, pair<string, string>> rules;
    auto group = [&](string name, string op, initializer_list<string> keys) {
        for (const auto &k : keys)
            check(rules.emplace(k, make_pair(name, op)).second, "duplicate test");
    };
    group("transfer", ">0", {"TXF_early","TXF_u16","TXH_early","TXH_u16","TXD_early","TXD_u16"});
    group("attribution", ">0", {"TXR_early","TXY_early","PH_early","PR_early","PY_early"});
    group("practical", ">3", {"PF_early"});
    group("practical", ">0", {"PN_early","CF_early","CN_early"});
    group("practical", ">-1", {"PF_full","PN_full"});
    group("practical", ">=-1", {"CF_full","CN_full"});
    group("practical", "<1", {"PG_gross","PG_lost"});
    group("smaller", ">-1", {"PW_early","PW_full","PW_ret"});
    Input in("decisions.tsv");
    set<Key> seen, misses;
    for (int i = 0; i < 48; ++i) {
        auto r = in.next();
        int p;
        string gate, label, op, verdict;
        check(bool(r >> p >> gate >> label) && (p == 0 || p == 1) &&
              seen.emplace(p, label).second, in.where());
        auto x = estimate(differences.at({p, label}));
        for (int j = 0; j < 5; ++j) number(r, x[j], in);
        check(bool(r >> op >> verdict) && r.eof() &&
              rules.at(label) == make_pair(gate,op), in.where());
        bool passed = op == "<1" ? x[4] < 1 : op == ">=-1" ? x[3] >= -1 :
                      x[3] > (op == ">3" ? 3 : op == ">-1" ? -1 : 0);
        check(verdict == (passed ? "pass" : "miss"), in.where());
        if (!passed) misses.emplace(p,label);
    }
    in.end();
    check(misses == set<Key>{{0,"PN_early"},{1,"PN_early"},{0,"CN_early"},{1,"CN_early"}},
          "unexpected decision pattern");
}

void report() {
    cout << "Verified 369 blocks, 8192 series, 892 paired contrasts and 48 decisions.\n"
         << "Untried cues after 16 shared observations\n" << fixed << setprecision(2);
    for (int p : {0, 1}) {
        cout << (p ? "Shifted" : "Main") << "   initial " << mean(prefixes.at({p,"TXF_u16"}))
             << "%   learned " << mean(prefixes.at({p,"TXG_u16"}))
             << "%   ordinary " << mean(prefixes.at({p,"TXN_u16"})) << "%\n";
    }
    cout << "44 passed. All four strict early comparisons with the ordinary signed table missed.\n";
}
} // namespace

int main(int argc, char **argv) {
    try {
        check(argc == 2, "expected the directory of decompressed tables");
        readEvidence(argv[1]);
        checkTables();
        checkDecisions();
        report();
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "Orchard check failed at " << e.what() << '\n';
        return 1;
    }
}
