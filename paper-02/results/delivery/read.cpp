#include "table.hpp"

struct Stats{
    vector<double> values;
    double mean()const{return accumulate(values.begin(),values.end(),0.)/values.size();}
    double se()const{
        const double avg=mean(), n=values.size();
        double ss=0;for(double v:values)ss+=(v-avg)*(v-avg);
        return sqrt(ss/(n*(n-1)));
    }
};
struct Level {double early,full;};
const string names[]={"M","P","R","P-off","O"};
const string budgets[]={"Unrestricted","CPU-bank","CPU-room","Deadline"};
const int copies[]={32,24,24,6};
int programs(char law){return law=='A'?104:72;}
vector<string> contrasts(){
    vector<string> keys;
    for(char p:string("fgisuvz"))keys.push_back(string("RM")+p);
    for(int mode:{1,2})for(int a:{0,1,4})for(int h:{32,8})
        keys.push_back("cpu"+to_string(mode)+"."+to_string(a)+"i."+to_string(h));
    for(string s:{"full0i","full1g","full1i","full4i","full5i","interaction",
                  "over1g","over1i","over4i","over5i"})keys.push_back(s);
    return keys;
}
void pairedTests(const Level (&levels)[2][4][5]){
    Table reference("limits.tsv","law\tcontrast\tprograms\tmean\tse\tlower\trule\tdecision");
    ifstream data("paired.tsv"); string line,header="law\tprogram";
    auto keys=contrasts();for(auto &key:keys)header+="\t"+key;
    require(getline(data,line) && line==header,"paired header");
    cout<<"\nProgram-level checks in points. Lower = mean - 3.4 SE.\n";
    cout<<"law contrast mean lower test verdict\n";
    int tests=0;
    for(char law:{'A','B'}){
        int n=programs(law);
        map<string,Stats> stats;
        for(int j=0;j<n;j++){
            require(bool(getline(data,line)),"incomplete pairs");
            istringstream in(line);char l;int id;
            require(in>>l>>id && l==law && id==(law=='A'?6408:6512)+j,"program order");
            for(auto &key:keys){
                double x;
                require(in>>x && isfinite(x) && abs(x)<=200,"bad pair");
                int tapes=key.find("cpu")==0?24:32;
                int rooms=key.find("full")==0||key.find(".32")!=string::npos?32:8;
                double ticks=x*rooms*tapes/100.;
                closeTo(ticks,round(ticks),1e-6);
                stats[key].values.push_back(x);
            }
            string tail;require(!(in>>tail),"extra contrast");
            closeTo(stats["interaction"].values.back(),
                    stats["RMi"].values.back()-stats["RMs"].values.back(),1e-7);
        }
        for(const string &key:keys) {
            const auto &s=stats.at(key);
            double mean=s.mean(),se=s.se(),lower=mean-3.4*se;
            char l;string name,rule,verdict;int expected;double e,err,bound;
            reference.read(l,name,expected,e,err,bound,rule,verdict);
            require(l==law && name==key && n==expected,"reference labels");
            closeTo(e,mean,1e-7);closeTo(err,se,1e-7);closeTo(bound,lower,1e-7);
            bool cpu=key.find("cpu")==0,early=key.find("over")==0;
            bool full=key=="full0i"||key=="full1i"||key=="full4i";
            bool main=key=="RMi";
            if(!cpu&&!early&&!full&&!main){
                require(rule=="report" && verdict=="-","report only");continue;
            }
            int margin=main?3:(full||key.find(".32")!=string::npos?-1:0);
            string test=string(cpu?"mean>":"lower>")+to_string(margin);
            string result=(cpu?mean:lower)>margin?"pass":"miss";
            require(rule==test&&result==verdict,"gate");
            if(cpu||full||main||key=="over1i"||key=="over4i"){
                int mode=cpu?key.at(3)-'0':0;
                int arm=main?0:key.at(cpu?5:4)-'0';
                auto &v=levels[law-'A'][mode];
                double diff=margin==-1?v[2].full-v[arm].full:v[2].early-v[arm].early;
                closeTo(diff,mean,1e-7);
            }
            cout<<law<<" "<<key<<" "<<mean<<" "<<lower<<" "<<test<<" "<<result<<'\n';
            tests++;
        }
    }
    require(!getline(data,line)&&data.eof()&&tests==40,"gate count");
    reference.end();
    cout<<"Verified 58 paired summaries including 40 threshold decisions.\n";
}
void history(){
    Table t("common.tsv","law\tarm\tclass\ttapes\tmean_support\taccuracy_pct");
    double acc[2][2][5]{},support[2][2]{};
    set<string> seen;
    for(int i=0;i<12;i++){
        char law;int arm,group,tapes;double n,p;
        t.read(law,arm,group,tapes,n,p);
        require((law=='A'||law=='B')&&(arm==0||arm==2||arm==4)&&(group==3||group==4)
            &&tapes==10&&n>0&&n<=256&&p>=0&&p<=100,"prefix");
        require(seen.insert(string(1,law)+to_string(arm)+to_string(group)).second,"duplicate prefix");
        double &size=support[law-'A'][group-3];
        if(size)closeTo(size,n);else size=n;
        acc[law-'A'][group-3][arm]=p;
    }
    t.end();
    cout<<"\nLeast-visited collection, 10 tapes/program. Mean support and accuracy % M R O\n";
    for(int i:{0,1})for(int j:{0,1}){
        auto &v=acc[i][j];if(j)closeTo(v[0],v[2]);
        cout<<char('A'+i)<<(j?" repeat ":" new-with-donor ")<<support[i][j]<<" "
            <<v[0]<<" "<<v[2]<<" "<<v[4]<<'\n';
    }
    Table q("reversal.tsv","law\tarm\tprograms\ttapes\tfirst_correct\tchanged_pct\tbroken\treturned_pct");
    cout<<"\nSeparate reversal programs (36 x 24). Initial correct, broken, changed %, restored %\n";
    for(string key:{"2i","4i"})for(char panel:{'X','Y'}){
        char l;string arm;int programs,tapes;double first,changed,broken,after;
        q.read(l,arm,programs,tapes,first,changed,broken,after);
        require(l==panel&&arm==key&&programs==36&&tapes==24&&first>=broken&&first<=256
            &&broken>=0&&changed>=0&&changed<=100&&after>=0&&after<=100,"reversal");
        cout<<char(l-'X'+'A')<<" "<<names[arm[0]-'0']<<" "<<first<<" "<<broken<<" "<<changed<<" "<<after<<'\n';
    }
    q.end();
}
void separate(){
    Table t("separate.tsv","law\tbudget\trooms\tprograms\tstreams\testimator\tpooling");
    cout<<"\nDifferent study. Estimator minus pooling, pp at 8 and 32, added lead in deliveries/stream (9-32)\n";
    for(string mode:{"nodes48","cpu"})for(char law:{'B','A'}){
        double previous=0;
        cout<<law<<" "<<mode;
        for(int h:{8,32}){
            string b;char l;int r,n,streams,x,y;
            t.read(l,b,r,n,streams,x,y);
            require(l==law&&b==mode&&r==h&&n==programs(law)&&streams==n*(mode=="cpu"?64:128)
                &&min(x,y)>=0&&max(x,y)<=streams*h,"separate exposures");
            double lead=double(x-y)/streams;
            cout<<" "<<lead*100/h;
            if(h==32)cout<<" "<<lead-previous<<'\n';
            previous=lead;
        }
    }
    t.end();
}
void report(){
    Table t("levels.tsv","law\tmode\tarm\tprograms\ttapes\tpct8\tpct32\tplayer_us\tskips");
    Level levels[2][4][5]{};
    for(char law:{'A','B'})for(int mode=0;mode<4;mode++){
        cout<<setprecision(3)<<law<<" "<<budgets[mode]<<" ("<<programs(law)<<" x "<<copies[mode]<<")\n";
        auto &v=levels[law-'A'][mode];
        for(int a=0;a<5;a++){
            char l;int m,n,k;string arm;double us,skip;
            t.read(l,m,arm,n,k,v[a].early,v[a].full,us,skip);
            require(l==law && m==mode && arm==to_string(a)+"i" && n==programs(law)&&k==copies[mode]
                &&us>0&&skip>=0&&skip<=512&&(mode||skip==0),"levels");
            for(int h:{8,32}){
                double pct=h==8?v[a].early:v[a].full;
                require(pct>=0&&pct<=100,"percent");
                double count=pct*n*k*h/100;
                closeTo(count,round(count),.00001);
            }
            cout<<setprecision(2)<<names[a]<<" "<<v[a].early<<"% "<<v[a].full<<"% "
                <<setprecision(3)<<us/1000<<" ms "<<skip<<" skipped\n";
        }
        cout<<setprecision(2)<<"Early points: R-M "<<v[2].early-v[0].early<<", P minus P-off "
            <<v[1].early-v[3].early<<", O-R "<<v[4].early-v[2].early<<'\n';
        if(!mode)cout<<"Later 9-32 points R-M "<<(4*(v[2].full-v[0].full)-(v[2].early-v[0].early))/3
            <<", R-O "<<(4*(v[2].full-v[4].full)-(v[2].early-v[4].early))/3<<'\n';
    }
    t.end();pairedTests(levels);history();separate();
}
