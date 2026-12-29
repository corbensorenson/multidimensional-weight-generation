#include <algorithm>
#include <numeric>
#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <cmath>
#include <map>
#include <vector>
#include <set>
#include <string>
#include <zlib.h>
using namespace std;
using V=vector<double>;
using Table=map<string,V>;
void ck(bool b,string s){if(!b)throw runtime_error(s);}
double percentOf(double x,double n){ck(n>0,"no denominator");return 100*x/n;}
struct Summary{
 Table raw,derived,delta;
 int n=0;
 void test(string name,double val){delta[name].push_back(val);}
 void collect(Table&b,int panel,int starts){
 int lessons=panel<2?8:32;
 int denom=starts*(lessons-1)*32;
 int targets=starts*(lessons-4);
 n++;
 for(auto&it:b){
 auto name=it.first;auto&z=it.second;V d;
 if(name[0]=='T'){
 if(name[2]=='I'){ck(z.size()==10&&z[2]==z[3]&&z[4]+z[5]==7*starts,"influence");
 for(double x:z)d.push_back(x/starts);}
 else{
 ck(z.size()==29&&z[28]==(name[1]=='X'?4:1)*starts,"fork");
 for(int k=0;k<7;k++){ck(z[k]>=0&&z[k]<=(1<<k)*z[28]&&(!k||z[k]>=z[k-1]),"play fork");d.push_back(percentOf(z[k],(1<<k)*z[28]));}
 for(int j=11;j<=23;j+=4){
 ck(z[j]>=0&&z[j]<=z[j+1]&&z[j+1]>0&&z[j+1]<=32*z[28],"held");
 d.push_back(percentOf(z[j],z[j+1]));}
 for(int j=11;j<=23;j+=4)d.push_back(z[j+2]/z[j+1]);
 d.push_back(percentOf(z[7],z[8]));d.push_back(percentOf(z[9],z[10]));d.push_back(z[27]/z[28]);}
 }else if(name[0]=='V'){
 ck(z.size()==18,"change");
 for(int j=0;j<14;j++){int den=j==12?64:j==13?16:j%6==1?1:j%6==2?16:j%6==3?64:32;
 d.push_back(percentOf(z[j],starts*den));}}
 else{
 ck(z.size()==50&&z[14]==targets&&z[15]==lessons*64*starts&&z[16]+z[18]==z[15],"shape");
 ck(z[42]+z[44]==64*targets&&z[43]+z[45]==z[6],"sum");
 for(int j=0;j<7;j++){ck(z[j]>=0&&z[j]<=(1<<j)*targets&&(!j||z[j]>=z[j-1]),"wins");d.push_back(percentOf(z[j],(1<<j)*targets));}
 for(int j=7;j<=13;j++)d.push_back(percentOf(z[j],(1<<(j-7))*denom/32));
 if(name[0]!='C'){
 ck(z[18]==0&&z[20]-z[22]+z[23]==z[21]&&z[20]<=denom&&z[24]>=z[22],"retention");
 for(int j:{20,21})d.push_back(percentOf(z[j],denom));
 for(int j:{22,23,24})d.push_back(percentOf(z[j],j==23?denom:z[20]));
 d.push_back(z[25]?percentOf(z[26],z[25]):-1);
 d.push_back(percentOf(z[27],32*starts));d.push_back(percentOf(z[28],denom));
 }else d.resize(22);
 for(int j:{17,18,36,37,38,39,40,41,46,47,48,49})d.push_back(z[j]/starts);
 d.push_back(percentOf(z[43],z[42]));d.push_back(percentOf(z[45],z[44]));
 d.push_back(percentOf(z[29],denom/32));d.push_back(percentOf(z[30],32*lessons*starts));
 d.push_back(percentOf(z[31],16*lessons*(lessons-1)*starts));
 for(int j=32;j<=35;j++)d.push_back(percentOf(z[j],denom));
 }
 auto&v=raw[name];auto&w=derived[name];if(!v.size()){v.resize(z.size());w.resize(d.size());}
 for(size_t i=0;i<v.size();i++)v[i]+=z[i]/starts;for(size_t i=0;i<d.size();i++)w[i]+=d[i];
 }
 auto perf=[&](string a,int k){auto&z=b.at(a);return percentOf(z[k],(1<<k)*targets);};
 for(auto&it:b){auto a=it.first;
 if(a[0]=='P'||a[0]=='C'||a[0]=='B'){
 string lab=a.substr(0,1)+"G";
 for(int j:{4,6})test(a+(j==4?"_early":"_full"),perf(lab,j)-perf(a,j));
 if(a[0]!='C')test(a+"_ret",percentOf(b.at(lab)[13]-b.at(a)[13],denom*2));
 }
 if(a[0]=='T'&&a[2]!='I'){
 auto&z=it.second;auto&g=b.at(a.substr(0,2)+"G");ck(z[0]==g[0],"first");
 if(a[2]=='N')ck(z==g,"equivalent");
 test(a+"_early",percentOf(g[4]-z[4],16*g[28]));
 for(int k=11;k<=23;k+=4){ck(z[k+1]==g[k+1],"actions");test(a+"_u"+to_string(k==11?1:k==15?4:k==19?8:16),percentOf(g[k]-z[k],g[k+1]));}
 }}
 for(string m:{"PG","PL","PN","PW","Psmall","BG"}){
 auto&z=b.at(m);test(m+"_lost",percentOf(z[20]-z[21],denom));test(m+"_gross",percentOf(z[22],z[20]));
 test(m+"_ever",percentOf(z[24],z[20]));}
 if(panel<2){
 auto&a=b.at("PG");auto&o=b.at("PN");for(int j:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,19,20,21,22,23,24,25,26,27,28})ck(a[j]==o[j],"ordinary");
 ck(a[36]*2<=b.at("PW")[36],"state");
 }
 }
 void show(int t){
 ck(n==(t<2?3072:256),"size");
 for(auto&it:derived){cout<<"A "<<t<<" "<<it.first<<" "<<n;for(auto x:it.second)cout<<" "<<x/n;cout<<"\n";}
 for(auto&it:raw){cout<<"R "<<t<<" "<<it.first<<" "<<n;for(auto x:it.second)cout<<" "<<x/n;cout<<"\n";}
 for(auto&it:delta){auto&v=it.second;ck(int(v.size())==n,"bad series");
 double m=accumulate(v.begin(),v.end(),0.)/n,z=0;for(double x:v)z+=(x-m)*(x-m);double se=sqrt(z/(n-1)/n),adj=4*se;
 sort(v.begin(),v.end());if(v.front()==0&&v.back()==0)adj=100*(1-pow(.05/128,1./n));
 double half=se*(n==3072?1.962:1.970);
 cout<<"I "<<t<<" "<<it.first<<" "<<n<<" "<<m<<" "<<m-half<<" "<<m+half<<" "<<m-adj<<" "<<m+adj<<" "<<v.front()<<" "<<v.back()<<" "<<(n*m-v.back())/(n-1)<<" "<<(n*m-v.front())/(n-1)<<" "<<count_if(v.begin(),v.end(),[](double x){return x>0;})<<"\n";}
 }
};
int main(){
 cout<<setprecision(12);ifstream list("ROSTER");map<int,Summary> data;string line;int idx=0;
 while(getline(list,line)){istringstream f(line);int i,t,r,id;f>>i>>t>>r;ck(i==++idx&&r==8,"header");gzFile stream=gzopen(("jobs/q"+to_string(i)+"/rows.gz").c_str(),"rb");ck(stream,"gz");char buf[4096];
 while(f>>id){Table b;int rows=t<2?113:99;
 for(int j=0;j<rows;j++){
 ck(gzgets(stream,buf,sizeof buf)&&string(buf).back()=='\n',"partial");istringstream h(buf);int a,k,y;string name;h>>a>>k>>name>>y;ck(h&&a==t&&k==id&&y==r&&!b.count(name),"id");
 V v;double x;while(h>>x){ck(isfinite(x),"number");v.push_back(x);}ck(h.eof(),"end");b[name]=v;}
 data[t].collect(b,t,r);}
 ck(!gzgets(stream,buf,sizeof buf)&&gzeof(stream)&&gzclose(stream)==Z_OK,"extra");}
 ck(idx==369&&data.size()==10,"roster");for(auto&g:data)g.second.show(g.first);}
