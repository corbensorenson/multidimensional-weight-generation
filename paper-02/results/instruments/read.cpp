// Saved instrument summaries only. Each side is joined before any averaging.
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <map>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>
using namespace std;

void require(bool ok,const string& reason){if(!ok) throw runtime_error(reason);}
using Key=tuple<int,int,int,int,string,int>;
map<Key,double> records;
void load(){
    ifstream in("units.tsv"); string line;
    require(getline(in,line)&&line=="family\tunit\tendpoint\tsweep\tarm\tfield\tvalue","header");
    while(getline(in,line)){
        istringstream row(line); int f,u,e,s,k; string a; double x;
        require(count(line.begin(),line.end(),'\t')==6 &&
                (row>>f>>u>>e>>s>>a>>k>>x)&&row.eof()&&isfinite(x),"row");
        require(records.emplace(Key{f,u,e,s,a,k},x).second,"duplicate key");
    }
    require(in.eof()&&!in.bad()&&records.size()==13888,"coverage");
}
using Values=vector<double>;
struct Group {
    int f,e,s,n,offset;
    map<pair<string,int>,Values> cells;
    Group(int family,int endpoint,int sweep,int size,int first=0):
        f(family),e(endpoint),s(sweep),n(size),offset(first){}
    const Values& field(string arm,int k=7){
        auto& v=cells[{arm,k}];
        if(!v.empty())return v;
        for(int i=1;i<=n;i++){
            auto it=records.find({f,i+offset,e,s,arm,k});
            require(it!=records.end(),"missing family, ID, endpoint, sweep, arm or field");
            double x=it->second;
            if(k>=24)require(x>=0&&floor(x)==x&&x<=48*32,"invalid count");
            else if(k<14||k>16)require(x>0,"nonpositive error or denominator");
            v.push_back(x);records.erase(it);
        }
        return v;
    }
    // Left minus right. Positive favors the right for error reductions.
    // A missing right operand is the zero reference for precomputed rises.
    void emit(string tag,string mode,const Values& l,const Values& r={},
              const Values& eligible={},double mult=4.25){
        int pos=0,neg=0,low=0,high=0;
        Values z;double sl=0,sr=0;
        for(int i=0;i<n;i++){
            if(!eligible.empty()&&!eligible[i])continue;
            const double x=l[i],y=r.empty()?0:r[i];
            sl+=x;sr+=y;
            double d=x-y;
            if(mode=="pct"){require(x>0,"bad denominator");d=100*(1-y/x);}
            require(isfinite(d),"bad difference");
            if(z.empty()||d<z[low])low=int(z.size());
            if(z.empty()||d>z[high])high=int(z.size());
            z.push_back(d);pos+=d>0;neg+=d<0;
        }
        int m=int(z.size());require(m>1,"unpaired sample");
        double avg=accumulate(z.begin(),z.end(),0.)/m,ss=0;
        for(double x:z)ss+=(x-avg)*(x-avg);
        double se=sqrt(ss/(m*(m-1.)));
        auto id=[&](int j){
            for(int i=0;i<n;i++)if(eligible.empty()||eligible[i])
                if(j--==0)return i+1+offset;
            throw runtime_error("ID");
        };
        cout<<f<<'\t'<<e<<'\t'<<s<<'\t'<<tag<<'\t'<<mode<<'\t'<<m<<'\t'
            <<sl/m<<'\t'<<sr/m<<'\t'<<avg<<'\t'<<pos<<'\t'<<m-pos-neg<<'\t'<<neg<<'\t'
            <<id(low)<<'\t'<<z[low]<<'\t'<<id(high)<<'\t'<<z[high]<<'\t';
        if(mult)cout<<avg-mult*se<<'\t'<<avg+mult*se;else cout<<"NA\tNA";
        if(mode=="pct")cout<<'\t'<<100*(1-sr/sl);else cout<<"\tNA";
        cout<<'\n';
    }
    void stationary(){
        emit("map_Z","gain",field("PZ"),field("HZ"));
        if(s==8)return;
        emit("Fs-HZ","pct",field("Fs"),field("HZ"),{},0);
        emit("F-HZ","gain",field("F"),field("HZ"),{},0);
        emit("map_P","gain",field("PP"),field("HP"));
        emit("map_H","gain",field("PH"),field("HH"));
        emit("prior_P","gain",field("PP"),field("PH"));
        emit("prior_H","gain",field("HP"),field("HH"));
        emit("literal_map_P","gain",field("P"),field("HV"),{},0);
        emit("literal_map_H","gain",field("PV"),field("H"),{},0);
        emit("joint","pct",field("P"),field("H"));
        emit("frozen","pct",field("H0"),field("H"));
        emit("vs_D","gain",field("D"),field("H"));
        emit("vs_K","gain",field("K"),field("H"));
    }
    void service(){
        emit("primary","pct",field("B12"),field("L12"));
        emit("nonselective","pct",field("A12"),field("L12"));
        if(e)return;
        for(string a:{"B12","L12"})for(int i=0;i<n;i++)
            require(abs(field(a)[i]-(field(a,8)[i]+field(a,9)[i])*.5)<1e-10,"first/eighth");
        const auto& old=field("L12",35);
        require(count(old.begin(),old.end(),0.)==(f==13?30:23),"eligible count");
        for(int i=0;i<n;i++){
            require(old[i]==field("L12",24)[i]&&field("L12",36)[i]>0,"exposure");
            require(old[i]||field("L12",14)[i]==0,"empty original group");
        }
        emit("affected","gain",field("B12"),field("L12"));
        emit("immediate","gain",field("B12",8),field("L12",8));
        emit("eighth","gain",field("B12",9),field("L12",9),{},0);
        emit("support","gain",field("B12",19),field("L12",19),{},0);
        emit("unchanged","excess",field("L12",10),field("K12",10));
        emit("null","excess",field("L12",11),field("K12",11));
        emit("global","excess",field("L12",12),field("R12",12));
        emit("initial","excess",field("L12",13),field("B12",13));
        emit("rise","excess",field("L12",14),{},old);
        emit("drift","excess",field("L12",15));
        emit("worst","excess",field("L12",16));
    }
    void switched(string law){
        require(field("L12",8)==field("B12",8),"unmatched first step");
        emit(law+"_first","excess",field("L12",8),field("B12",8),{},2);
        emit(law+"_eighth","excess",field("L12",9),field("B12",9),{},2);
    }
};
int main(int argc,char**)try{
    require(argc==1,"no arguments");load();
    cout<<fixed<<setprecision(10)
        <<"family\tendpoint\tsweep\tcomparison\tmode\tn\tleft\tright\tmean\tpositive\tties\tnegative\tminID\tmin\tmaxID\tmax\tlower\tupper\tratioPct\n";
    for(int f:{3,4}){
        int n=f==3?128:96;
        Group(f,0,8,n).stationary();
        for(int e:{0,1})Group(f,e,32,n).stationary();
        for(int e:{0,1})Group(f+10,e,64,n).service();
        Group(19,0,64,n,f==3?0:128).switched(f==3?"main":"shift");
    }
    require(records.empty()&&cout.good(),"unused row or output failure");
    return 0;
}catch(const exception& err){cerr<<err.what()<<'\n';return 1;}
