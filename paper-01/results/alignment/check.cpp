// Aggregate arithmetic only. Run with pairing.tsv, paired.tsv and overlap.tsv.
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
using namespace std;
void need(bool b) { if (!b) throw runtime_error("aggregate mismatch"); }
void near(double x, double y) { need(abs(x-y) <= 1e-10); }
istringstream row(istream& in) {
    string line;
    need(bool(getline(in,line)));
    return istringstream(line);
}
void finish(istream& in) { string extra; need(!(in>>extra)); }
int main(int argc, char** argv) try {
    need(argc==4);
    ifstream ref(argv[1]), gains(argv[2]), events(argv[3]);
    string line;
    getline(ref,line);
    need(line.find("rule\tseed\t")==0 && line.find("\thits\tn\tbits_per_image\t")!=string::npos);
    int hit[3][3];
    double loss[3][3];
    string start[3];
    for(int a=0;a<3;a++) for(int k=0;k<3;k++){
        auto in=row(ref);
        string arm,key,origin,split,comparison;
        int n,width,updates,batch,seen;
        double cpu,micros;
        need(bool(in>>arm>>key>>origin>>split>>width>>updates>>batch>>seen
                    >>hit[a][k]>>n>>loss[a][k]>>cpu>>micros>>comparison));
        finish(in);
        if(a==0) start[k]=key;
        need(arm==string(1,"AZP"[a]) && key==start[k] && split=="development" &&
             width==377 && updates==8192 && batch==64 && seen==524288 &&
             n==5000 && hit[a][k]>=0 && hit[a][k]<=n &&
             loss[a][k]>=0 && comparison=="equal_updates");
    }
    need(start[0]!=start[1] && start[1]!=start[2] && start[0]!=start[2]);
    finish(ref);
    getline(events,line);
    need(line=="event\tstart\tZ_only\tP_only\tboth");
    int sums[2][3]{}, net[3][2]{}, occupied[3][2]{};
    for(int t=0;t<2;t++) for(int k=0;k<3;k++){
        auto in=row(events);
        string kind;
        int ix,e[3];
        need(bool(in>>kind>>ix>>e[0]>>e[1]>>e[2]));
        finish(in);
        need(kind==(t?"harm":"repair") && ix==k+1);
        for(int j=0;j<3;j++){
            need(e[j]>=0 && e[j]<=5000);
            sums[t][j]+=e[j];
            occupied[k][t]+=e[j];
        }
        for(int j=0;j<2;j++) net[k][j]+=(t?-1:1)*(e[j]+e[2]);
    }
    finish(events);
    for(int k=0;k<3;k++){
        need(occupied[k][0]<=hit[0][k] && occupied[k][1]<=5000-hit[0][k]);
        for(int j=0;j<2;j++) need(net[k][j]==hit[0][k]-hit[j+1][k]);
    }
    cout<<"                   Z only   P only   both\n";
    for(int t=0;t<2;t++) cout<<(t?"Harms":"Repairs")<<"\t\t"
        <<sums[t][0]<<"\t"<<sums[t][1]<<"\t"<<sums[t][2]<<'\n';
    getline(gains,line);
    need(line=="control\tgain\tmean\tp025\tp975\tomit_1\tomit_2\tomit_3\timage_sum_sq\texact_sd\tmc_sd");
    for(int a=1;a<=2;a++) for(int b=0;b<2;b++){
        auto in=row(gains);
        string rule,unit;
        double mean,lo,hi,omit[3],square,sd,mc;
        need(bool(in>>rule>>unit>>mean>>lo>>hi>>omit[0]>>omit[1]>>omit[2]>>square>>sd>>mc));
        finish(in);
        need(rule==string(1,"AZP"[a]) && unit==(b?"bits":"pp"));
        double d[3], scale=(b?1.:100.)/15000.;
        for(int k=0;k<3;k++) d[k]=b?loss[a][k]-loss[0][k]:net[k][a-1]/50.;
        near(mean,(d[0]+d[1]+d[2])/3);
        for(int k=0;k<3;k++) near(omit[k],(d[(k+1)%3]+d[(k+2)%3])/2);
        need(square>=0 && lo<=mean && mean<=hi && sd>0 && abs(mc/sd-1)<=.04);
        near(sd,sqrt(square*scale*scale-mean*mean/5000));
        if(!b) for(double x:{lo,hi}) near(x*150,round(x*150));
        cout<<rule<<" "<<unit<<" gain "<<mean<<" interval as supplied ["<<lo<<", "<<hi<<"]\n";
    }
    finish(gains);
    cout<<"Arithmetic agrees. This check cannot recover image pairings or bootstrap endpoints.\n";
} catch(const exception& e) { cerr<<e.what()<<'\n'; return 1; }
