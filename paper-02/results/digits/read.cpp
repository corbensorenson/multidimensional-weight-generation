#include "table.hpp"
using Points=array<double,8>;
double avg(const Points &x){return accumulate(x.begin(),x.end(),0.)/8;}
double centered(const Points &x, const Points &y) {
    double s=0;for(int i=0;i<8;i++)s+=(x[i]-avg(x))*(y[i]-avg(y));
    return s;
}
double corr(const Points &x, const Points &y){
    return centered(x,y)/sqrt(centered(x,x)*centered(y,y));
}
// Rotation exponent in low two bits, reflection bit above it.
int act(int t,int x) {
    int rotation=(t%4+(t>=4?4-x%4:x%4))%4;
    return 4*((t/4)^(x/4))+rotation;
}
void report(){
    Table counts("counts.tsv","layout\tstart\tseed\tcorrect\timages");
    Table maps("maps.tsv","layout\tcells\tpreserved\tchecks\texact_actions");
    Table limits("intervals.tsv","contrast\tdf\testimate\tlow\thigh");
    int seeds[]={1183150995,149464238,208434706,597726253,180685707};
    double err[8][5]{};Points y{},x{},logCount{},raw{};
    string subgroup[8];
    for(int s=0;s<5;s++)for(int i=0;i<8;i++){
        string key;int start,seed,hit,n;
        counts.read(key,start,seed,hit,n);
        require(key=="L"+to_string(i+1) && start==s+1 && seed==seeds[s] && n==5000 && hit>=0 && hit<=n,"validation roster");
        err[i][s]=100.*(n-hit)/n; y[i]+=err[i][s]/5;
    }
    counts.end();
    cout<<"layout preserved/448 exact_actions mean_error_pct\n";
    for(int i=0;i<8;i++) {
        string id,grid,actions;int expected,n;
        maps.read(id,grid,expected,n,actions);
        require(id=="L"+to_string(i+1) && grid.size()==64 && n==448,"map roster");
        for(char c='0';c<='7';c++)require(count(grid.begin(),grid.end(),c)==8,"unbalanced slots");
        int preserved=0;
        for(int t=0;t<8;t++) {
            int same=0;
            for(int j=0;j<64;j++)
                same+=grid[j]==grid[8*act(t,j/8)+act(t,j%8)];
            if(t)preserved+=same;
            if(same==64)subgroup[i]+=char('0'+t);
        }
        require(preserved==expected && subgroup[i]==actions,"orientation counts");
        x[i]=double(preserved)/n;raw[i]=actions.size();logCount[i]=log2(raw[i]);
        cout<<id<<" "<<preserved<<"/448 "<<actions<<" "<<setprecision(3)<<y[i]<<'\n';
    }
    maps.end();
    auto check=[&](string name,int df,double mean,double se){
        string key;int deg;double point,lo,hi;
        limits.read(key,deg,point,lo,hi);
        require(key==name && deg==df && lo<hi,"interval label or order");
        double half=(df==6?2.446911851144969:2.776445105197793)*se;
        closeTo(point,mean);closeTo(lo,mean-half);closeTo(hi,mean+half);
        cout<<name<<" "<<setprecision(df==6?6:4)<<mean<<" ["<<mean-half<<", "<<mean+half<<"] df="<<df<<'\n';
        if(df==6)cout<<"Planned slope: "<<(mean+half<0?"pass":mean-half>0?"reversed":"unclear")<<'\n';
    };
    double slope=centered(x,y)/centered(x,x),rss=0;
    for(int i=0;i<8;i++) {
        double residual=y[i]-avg(y)-slope*(x[i]-avg(x));rss+=residual*residual;
    }
    cout<<"Error points, two-sided 95% intervals\n";
    check("slope",6,slope,sqrt(rss/6/centered(x,x)));
    for(int i=0;i<8;i+=2){
        require(x[i]==x[i+1],"different overlap");
        double d=y[i]-y[i+1],ss=0;
        for(int j=0;j<5;j++){double v=err[i][j]-err[i+1][j]-d;ss+=v*v;}
        check("L"+to_string(i+1)+"-L"+to_string(i+2),4,d,sqrt(ss/20));
    }
    limits.end();
    require(subgroup[7]==subgroup[5] && x[7]>x[5],"same subgroup comparison");
    cout<<"Descriptive L8 minus L6: "<<setprecision(3)<<y[7]-y[5]<<" points\n";
    cout<<setprecision(5)<<"Post hoc correlation of overlap with log2(count): "<<corr(x,logCount)<<'\n';
    cout<<"R squared, overlap / log2(count) / count:";
    for(auto z:{x,logCount,raw})cout<<" "<<corr(z,y)*corr(z,y);
    cout<<'\n';
}
