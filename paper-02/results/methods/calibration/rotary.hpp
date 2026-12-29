#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <iostream>
#include <numeric>
#include <cassert>
#include <cstring>
#include <ctime>
#include <cstdint>
#include <map>
#include <set>
#include <iomanip>
using namespace std;
using U=uint64_t;using V=vector<double>;
constexpr double pi=3.141592653589793,scale=.5;
double sq(double x){return x*x;}
double cpu(){return 1e-9*clock_gettime_nsec_np(CLOCK_PROCESS_CPUTIME_ID);}
U mix(U x){x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
U key(int f,int u,int role,int j=0){return mix((205ULL<<56)+(U(f)<<48)+(U(u)<<30)+(U(role)<<20)+j);}
struct RNG{
 U seed;
 double r(){return double(mix(seed+=0x9e3779b97f4a7c15ULL)>>11)*0x1p-52-1;}
 double n(){return r()+r()+r();}
 int idx(int n){return int((1+r())*.5*n);}
};
struct X{double a,b;};
struct Row{X x;double y,weight;};
using Rows=vector<Row>;
struct Machine{
 double p[12];bool shift;
 Machine(U seed,bool sh=false):shift(sh){RNG r{seed};for(auto &a:p)a=r.r();}
 double truth(X x)const{
  // Encoder readings on two eccentric discs, tangential cam displacement and local wear.
  double a=x.a,b=x.b;
  double u=atan2(sin(a)+.21+.04*p[0],cos(a)-.27)+.24*sin(b+.16*p[1]);
  double v=atan2(sin(b)-.19,cos(b)+.18+.05*p[2])-.21*sin(a+.14*p[3]);
  if(shift){u+=.115*tanh(2.1*cos(a-b));v-=.095*sin(b+b+.6);}
  double lever=(.67+.23*p[4])*cos(u+pi*p[5])+.42*sin(v+pi*p[6]);
  double mesh=.46*cos(2*u-v+pi*p[7])+.29*sin(u+2*v+pi*p[8]);
  double cam=exp(5*(cos(a+pi*p[9])-1))*(.14+.06*p[10])*tanh(3*sin(b+.5));
  return lever+mesh+cam+.07*cos(a-.4)+.04*p[11]*abs(sin(3*b));
 }
 Rows patch(X center,U seed,int n,double rad=.21)const{
  Rows d;RNG r{seed};
  for(int i=0;i<n;i++){
   X x{center.a+rad*r.r(),center.b+rad*r.r()};
   d.push_back({x,truth(x)+.022*r.n(),1+.2*r.r()});
  }return d;
 }
};
void append(Rows&x,const Rows&y){x.insert(x.end(),y.begin(),y.end());}
struct Freq{int i,j;bool sinpart;};
struct Lattice{int h,v;int size()const{return (2*h+1)*(2*v+1);} Freq operator[](int i)const{
 if(!i)return {0,0,false};int pos=(i-1)/2;bool s=(i%2)==0;
 if(pos<v)return {0,pos+1,s};pos-=v;return {1+pos/(2*v+1),pos%(2*v+1)-v,s};}};
constexpr Lattice small{3,2},full{4,3},mom{6,4};
V trig(const Lattice&b,X x){
 V out(b.size());out[0]=1;
 for(int i=1;i<(int)b.size();i+=2){
  double a=b[i].i*x.a+b[i].j*x.b;out[i]=cos(a);out[i+1]=sin(a);
 }return out;
}
double moment(const V&v,int i,int j,bool s){
 int sign=1;if(i<0||(!i&&j<0)){i=-i;j=-j;sign=-1;}
 if(!i&&!j)return s?0:v[0];
 assert(i<=6&&abs(j)<=4);
 int q=i?4+(i-1)*9+j+4:j-1;
 return (s?sign:1)*v[1+2*q+s];
}
double entry(const V&v,Freq x,Freq y){
 if(!x.sinpart&&y.sinpart)swap(x,y);
 double a=moment(v,x.i+y.i,x.j+y.j,x.sinpart!=y.sinpart);
 double b=moment(v,x.i-y.i,x.j-y.j,x.sinpart!=y.sinpart);
 return .5*(b+(x.sinpart&&y.sinpart?-a:a));
}
V gram(const V&history,int n,bool compact){
 V a(n*n);int p=0;
 for(int i=0;i<n;i++)for(int j=0;j<=i;j++)a[i*n+j]=a[j*n+i]=compact?entry(history,small[i],small[j]):history[p++];
 return a;
}
double dot(const V&v,const V&w){return inner_product(v.begin(),v.end(),w.begin(),0.);}
bool factor(V&a,int n){
 for(int i=0;i<n;i++)for(int j=0;j<=i;j++){
  double t=a[i*n+j];for(int k=0;k<j;k++)t-=a[i*n+k]*a[j*n+k];
  if(!isfinite(t)||(i==j&&t<=1e-13))return false;
  a[i*n+j]=i==j?sqrt(t):t/a[j*n+j];
 }
 return true;
}
V solve(const V&a,V y){
 int n=y.size();
 for(int i=0;i<n;i++){for(int k=0;k<i;k++)y[i]-=a[i*n+k]*y[k];y[i]/=a[i*n+i];}
 for(int i=n-1;i>=0;i--){for(int k=i+1;k<n;k++)y[i]-=a[k*n+i]*y[k];y[i]/=a[i*n+i];}
 return y;
}
void add(V&g,V&y,const V&z,Row r,bool compressed,X arg){
 int n=z.size(),p=0;
 if(compressed){
  auto t=trig(mom,arg);for(int i=0;i<117;i++)g[i]+=t[i]*r.weight;
 }else for(int i=0;i<n;i++)for(int j=0;j<=i;j++)g[p++]+=r.weight*z[i]*z[j];
 for(int i=0;i<n;i++)y[i]+=r.weight*z[i]*r.y;
}
V fit0(const Rows&d){
 V g(117),y(35);
 for(auto r:d)add(g,y,trig(small,r.x),r,true,r.x);
 V m=gram(g,35,true);for(int i=0;i<35;i++)m[i*35+i]+=.3;
 assert(factor(m,35));return solve(m,y);
}
double mse(const V&h,const Rows&d){
 double v=0;for(auto&r:d)v+=sq(dot(h,trig(small,r.x))-r.y);return v/d.size()/scale;
}
