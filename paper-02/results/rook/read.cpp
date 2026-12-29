#include "table.hpp"

void report() {
    Table parents("parents.tsv","method\tstored_bytes\texpanded_sha256");
    Table data("requests.tsv","family\tmethod\trequests\tnegative\tpositive\tadded\tlost\texact\tnoop\twrong\tcollateral");
    Table patch("exception.tsv","weights\taddress_and_tag\tcrc\taccepted\tcorrupt_refused");
    vector<string> expected={"center","greedy","original","center","random","preserve","literal"};
    struct Totals {int yes, gain, lost, exact, failures;};
    vector<Totals> rows;
    string common;
    for(int i=0;i<7;++i) {
        string group, name, same, noop, wrong, collateral;
        int n,negative,positive,gain,loss;
        data.read(group,name,n,negative,positive,gain,loss,same,noop,wrong,collateral);
        require(group==(i<2?"free":"guarded") && name==expected[i] && n==2*49152,"arm or denominator");
        require(min({negative,positive,gain,loss})>=0 && max({negative,positive,gain,loss})<=49152,"signed counts");
        int yes=negative+positive, exact=-1, failures=-1;
        if(i<2) {
            require(same=="-" && noop=="-" && wrong=="-" && collateral=="-","no instruction data");
        } else {
            string key, hash; int bytes;
            parents.read(key,bytes,hash);
            if(i==2) common=hash;
            require(name==key && bytes==14740 && hash==common && hash.size()==64,"parent binding");
            auto number=[](const string &s){
                int x=stoi(s); require(x>=0 && x<=98304 && to_string(x)==s,"instruction count"); return x;
            };
            exact=number(same);
            failures=number(noop)+number(wrong)+number(collateral);
            require(loss==0 && (i!=6 || failures==0),"preservation");
        }
        rows.push_back({yes,gain,loss,exact,failures});
    }
    data.end(); parents.end();
    int base=rows[2].yes;
    require(base>0 && rows[2].gain==0 && rows[2].failures==0,"original");
    cout<<"98,304 signed requests. A dash means the write outcome was not reported.\n";
    cout<<"family method reachable added lost same_write failed_write\n";
    for(int i:{2,0,1,3,4,5,6}) {
        auto r=rows[i];
        require(r.yes==base+r.gain-r.lost && r.lost<=base,"set balance");
        cout<<(i<2?"free ":i==2?"base ":"guarded ")<<expected[i]<<" "<<r.yes<<" "<<r.gain<<" "<<r.lost<<" ";
        if(i<2)cout<<"- -\n";
        else {
            require(r.exact+r.failures==base,"write balance");
            cout<<r.exact<<" "<<r.failures<<'\n';
        }
    }
    int best=max(rows[3].yes,rows[4].yes);
    int target=(105*best+99)/100, utility=(110*base+99)/100;
    cout<<setprecision(2)<<"Coverage vs stronger simple guard: "<<100.*(rows[5].yes-best)/best
        <<"% (need "<<target<<" requests), "<<(rows[5].yes>=target?"pass":"miss")<<'\n';
    cout<<"Literal guard growth: "<<100.*rows[6].gain/base<<"% (need "<<utility
        <<" requests), "<<(rows[6].yes>=utility?"pass":"miss")<<'\n';
    int weights,tag,crc,ok,bad;
    patch.read(weights,tag,crc,ok,bad);patch.end();
    require(weights==49152 && tag==3 && crc==4 && ok==2*weights && bad==ok,"exception");
    cout<<"Five guarded-study records: "<<16+7168*2+388<<" bytes each, same recorded expansion digest.\n";
    cout<<"Separate one-request record: "<<tag+crc<<" bytes, "<<14740+tag+crc<<" including base, excluding code.\n";
    cout<<"Reported successes "<<ok<<", corrupt records rejected "<<bad<<".\n";
}
