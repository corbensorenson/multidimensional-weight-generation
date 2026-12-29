// C++17. Two Kronecker factors, larger half first on each axis.
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

using std::string;
using std::vector;
static void require(bool ok, const char *msg) {
    if (!ok) throw std::runtime_error(msg);
}

struct Axis {
    int hi, lo;
    vector<int> to;
    explicit Axis(const string& bits) {
        require(!bits.empty() && bits.size() <= 10, "use 1 to 10 bits per axis");
        int n = int(bits.size()), seen = 0;
        hi = 1 << ((n+1)/2);
        lo = 1 << (n/2);
        to.resize(hi*lo);
        for (char c : bits) {
            int b = c-'0';
            require(b >= 0 && b < n && !(seen & (1<<b)), "invalid bit permutation");
            seen |= 1<<b;
            for (int i=0; i<hi*lo; ++i)
                to[i] = 2*to[i] + ((i>>b)&1);
        }
    }
};

// For original W[i,j], return flattened A and B indices.
// The search rearrangement is R[a,b]. Generation reads A[a]*B[b].
struct Layout {
    Axis row, col;
    int na() const { return row.hi*col.hi; }
    int nb() const { return row.lo*col.lo; }
    template<class Visit> void visit(Visit use) const {
        int w = 0;
        for (int p : row.to) for (int q : col.to) {
            int a = (p/row.lo)*col.hi + q/col.lo;
            int b = (p%row.lo)*col.lo + q%col.lo;
            use(w++,a,b);
        }
    }
};

template<class T> static vector<T> read_n(int n) {
    vector<T> x(n);
    for (auto& v : x) require(bool(std::cin >> v), "invalid or missing value");
    std::cin >> std::ws;
    require(std::cin.eof() && !std::cin.bad(), "extra input or read error");
    return x;
}
template<class T> static void print(const vector<T>& x, int width) {
    int k=0;
    for (auto& v : x) std::cout << v << (++k%width ? ' ' : '\n');
}

static void matrix(const Layout& t, const string& op) {
    int n = t.na()*t.nb();
    if (op=="expand") {
        auto x = read_n<double>(t.na()+t.nb());
        vector<double> y(n);
        t.visit([&](int i,int a,int b) {
            y[i] = x[a]*x[t.na()+b];
            require(std::isfinite(y[i]), "nonfinite product");
        });
        std::cout << std::setprecision(std::numeric_limits<double>::max_digits10);
        print(y,int(t.col.to.size()));
    } else {
        bool plain = op=="permute" || op=="unpermute";
        bool scatter = op=="scatter" || op=="permute";
        require(plain || scatter || op=="gather","unknown operation");
        int width=int(t.col.to.size());
        auto x = read_n<string>(n);
        vector<string> y(n);
        t.visit([&](int i,int a,int b) {
            int j=plain ? t.row.to[i/width]*width+t.col.to[i%width] : a*t.nb()+b;
            if (scatter) y[j]=x[i]; else y[i]=x[j];
        });
        print(y,op=="scatter" ? t.nb() : width);
    }
}

// Read the paper's nine rounded observations. Never average the three ratios.
static void report() {
    string s;
    const char *group[]={"fixed","random","chosen"};
    require(std::getline(std::cin,s) &&
        s=="seed\tgrouping\tfactor_values\tbits_per_byte\tfit_and_eval_elapsed_s","unexpected header");
    int rand_gain[3], pick_gain[3], r=0, c=0;
    for (int i=0; i<3; ++i) {
        int loss[3];
        for (int j=0; j<3; ++j) {
            string key=std::to_string(i)+"\t"+group[j]+"\t2688\t";
            require(std::getline(std::cin,s) && s.compare(0,key.size(),key)==0,"missing or reordered arm");
            s.erase(0,key.size());
            require(s.size()>=8 && s[1]=='.' && s[6]=='\t' && s[7]!='0',"invalid row");
            loss[j]=0;
            for (size_t k=0;k<s.size();++k) if (k!=1 && k!=6) {
                require(s[k]>='0' && s[k]<='9',"expected decimal digits");
                if (k<6) loss[j]=10*loss[j]+(s[k]-'0');
            }
        }
        r += (rand_gain[i]=loss[0]-loss[1]);
        c += (pick_gain[i]=loss[0]-loss[2]);
    }
    require(!std::getline(std::cin,s) && std::cin.eof() && !std::cin.bad(),"unexpected trailing row");
    require(c>0,"no positive chosen gain over fixed");
    std::cout << "Savings in bits/byte from rounded historical losses\n"
              << "seed  fixed-random  fixed-chosen  random-chosen\n" << std::fixed;
    auto line=[](int a,int b,int d) {
        std::cout << std::setw(14) << double(a)/d << std::setw(14) << double(b)/d
                  << std::setw(15) << double(b-a)/d << '\n';
    };
    std::cout << std::setprecision(4);
    for (int i=0;i<3;++i) { std::cout << "   " << i; line(rand_gain[i],pick_gain[i],10000); }
    std::cout << "mean" << std::setprecision(6);
    line(r,c,30000);
    std::cout << "Random share of mean chosen gain over fixed = " << r << '/' << c
              << " = " << std::setprecision(2) << 100.0*r/c << "%\n";
}

static void check() {
    // Synthetic cyclic orders move the original low bit to the front.
    // Check all cells using arithmetic halving, independent of bit-list parsing.
    int cells=0;
    auto axis=[](int n) { return Axis("0"+string("87654321").substr(9-n)); };
    for (int k=0;k<3;++k) {
        Layout t{axis(k==2?8:9),axis(k==0?7:9)};
        int rows=k==2?256:512, cols=k==0?128:512;
        int ca=k==0?16:32, cb=k==0?8:16;
        require(t.na()==(k==2?16:32)*ca && t.nb()==16*cb,"wrong factor shape");
        vector<int> perm(rows*cols,-1);
        t.visit([&](int i,int a,int b) {
            int row=i/cols,col=i%cols;
            int p=row/2+(row%2)*(rows/2), q=col/2+(col%2)*(cols/2);
            require(a==p/16*ca+q/cb && b==p%16*cb+q%cb,"wrong factor address");
            int& dst=perm.at(a*t.nb()+b);
            require(dst==-1,"duplicate destination");
            dst=i;
            ++cells;
        });
        t.visit([&](int i,int a,int b){ require(perm.at(a*t.nb()+b)==i,"inverse failed"); });
    }
    require(cells==458752,"wrong cell count");
    std::cout << "All " << cells << " synthetic addresses passed across three shapes.\n";
}

int main(int argc, char** argv) try {
    if (argc==2 && string(argv[1])=="report") report();
    else if (argc==2 && string(argv[1])=="check") check();
    else if (argc==4) matrix({Axis(argv[2]),Axis(argv[3])},argv[1]);
    else throw std::runtime_error("usage: order report|check | order permute|unpermute|scatter|gather|expand ROWBITS COLBITS");
    std::cout.flush();
    return std::cout ? 0 : 1;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
