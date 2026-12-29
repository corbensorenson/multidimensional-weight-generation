#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace std;

inline void require(bool ok, const string &what) {
    if (!ok) throw runtime_error(what);
}
inline void closeTo(double a, double b, double tolerance=1e-8) {
    require(isfinite(a) && isfinite(b) && abs(a-b)<tolerance,
            "disagreement: "+to_string(a)+" vs "+to_string(b));
}
struct Table {
    string name;
    ifstream f;
    int line=0;
    explicit Table(string file, const string &header): name(file), f(file) {
        string s;
        require(bool(getline(f,s)) && s==header, "missing file or wrong header: "+file);
    }
    template<class... Fields> void read(Fields&... fields) {
        string s, extra;
        require(bool(getline(f,s)), "missing row: "+name);
        ++line;
        istringstream in(s);
        require(count(s.begin(),s.end(),'\t')+1 == int(sizeof...(fields))
            && bool((in >> ... >> fields)) && !(in>>extra),
            name+" bad row "+to_string(line));
    }
    void end() {
        string extra;
        require(!getline(f,extra) && f.eof(), "extra rows: "+name);
    }
};
void report();
int main() {
    try { cout<<fixed; report(); return 0; }
    catch(const exception &e) { cerr<<"Rejected: "<<e.what()<<'\n'; return 1; }
}
