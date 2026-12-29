#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <numeric>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <map>
#include <set>
#include <vector>
#include <string>
#include <stdexcept>
#include <zlib.h>
using namespace std;
using U=uint64_t;using B=uint8_t;using Map=array<B,32>;using Bytes=vector<B>;using V=vector<double>;using D=array<int,4>;
void check(bool c,const string&m){if(!c)throw runtime_error(m);}
U mix(U x){x=(x^(x>>30))*0xbf58476d1ce4e5b9ULL;x=(x^(x>>27))*0x94d049bb133111ebULL;return x^(x>>31);}
U hashBytes(const B*p,size_t n){U h=1469598103934665603ULL;while(n--)h=(h^*p++)*1099511628211ULL;return h;}
const U space=hashBytes((const B*)"R152-orchard",12);
struct Random{
 U u;U next(){return mix(u+=0x9e3779b97f4a7c15ULL);}
 int pick(int n){return int((next()>>16)%n);}
 template<class T> void shuffle(T&t){for(int k=int(t.size());k>1;k--)swap(t[k-1],t[pick(k)]);}
};
struct Key{
 int split,id,rep;
 Random rng(int role,int game=0,int extra=0)const{
 check(split>=0&&split<16&&id>=0&&id<1000000&&rep>=0&&rep<4096&&role>0&&role<256&&game>=0&&game<256&&extra>=0&&extra<256,"namespace");
 return {mix(space^(U(split)<<60)^(U(id)<<40)^(U(rep)<<28)^(U(role)<<20)^(U(game)<<12)^U(extra))};}
};
Map balanced(){Map m;for(int x=0;x<32;x++)m[x]=x/8;return m;}
Map canonical(Map m){int next=0;int seen[4]={-1,-1,-1,-1};for(auto&x:m){if(seen[x]<0)seen[x]=next++;x=seen[x];}return m;}
Map shuffleMap(Random r){Map m=balanced();r.shuffle(m);return canonical(m);}
Map permute(Map m,Random r){r.shuffle(m);return canonical(m);}
int distance(Map a,Map b){int n=0;for(int i=0;i<32;i++)for(int j=0;j<i;j++)n+= (a[i]==a[j])!=(b[i]==b[j]);return n;}
Map coupled(Map old,Map next,Map base,Random r){
 // Relabel input cues carrying old to base. Exact old-to-next edit distance survives.
 array<array<int,8>,4> bins{};int count[4]={};for(int i=0;i<32;i++)bins[old[i]][count[old[i]]++]=i;
 D labels={0,1,2,3};r.shuffle(labels);for(auto&v:bins)r.shuffle(v);Map out;
 for(int i=0;i<32;i++){int j=labels[base[i]];out[i]=next[bins[j][--count[j]]];}return canonical(out);}
Map drawRelation(Random& r,int law){
 Map m{};
 D marks={0,1,2,3},belts=marks,twist=marks;r.shuffle(marks);r.shuffle(belts);r.shuffle(twist);
 for(int b=0;b<4;b++)for(int w=0;w<2;w++){
 int shift=r.pick(4),flip=r.pick(2);D sub={0,1,2,3};r.shuffle(sub);
 for(int t=0;t<4;t++){
 int x=t+4*b+16*w;
 if(law==1)m[x]=sub[(marks[t]^belts[b]^w)];
 else m[x]=((flip?3:1)*marks[t]+belts[b]+(w?twist[b]:0)+shift)%4;
 }}
 return canonical(m);}
#include "valid.inc"
struct Trial{array<B,64> x{},tie{},random{};};
struct World{
 U badge;Map y;B rare;Trial live,ret,common;array<B,32> eval{},fresh{};
};
struct Course{
 int law,n;Map truth;vector<World>w;
 Course(Key key,int type,int games):law(type),n(games),truth(makeRelation(Key{key.split,key.id,0}.rng(1),type)),w(n){
 auto order=key.rng(2);vector<int> ix(n);iota(ix.begin(),ix.end(),0);order.shuffle(ix);
 auto rare=key.rng(3);int rareB=rare.pick(4);
 set<U> badges;
 for(int j=0;j<n;j++){
 int h=ix[j];auto&g=w[j];g.rare=rareB;g.badge=key.rng(4,h).next()|1;check(badges.insert(g.badge).second,"badge");
 Map groups=truth;
 if(type==2||type==3)groups=shuffleMap(key.rng(5,h));
 if(type==4&&j>=4){ // columns orthogonal to the original groups
 for(int a=0;a<4;a++){int t=0;for(int i=0;i<32;i++)if(truth[i]==a)groups[i]=t++%4;}}
 if(type==5||type==6){ // two groups or eight, balanced visible context space
 for(int a=0;a<4;a++){int t=0;for(int i=0;i<32;i++)if(truth[i]==a)groups[i]=type==5?a/2:2*a+(t++%2);}}
 auto labels=key.rng(6,h);D tools={0,1,2,3};labels.shuffle(tools);D extra=tools;labels.shuffle(extra);
 for(int i=0;i<32;i++)g.y[i]=groups[i]<4?tools[groups[i]]:extra[groups[i]-4];
 auto faults=key.rng(7,h);Map path; iota(path.begin(),path.end(),0);faults.shuffle(path);
 for(int i=0;i<(type==1?3:2);i++){int x=path[i];g.y[x]=(g.y[x]+1+faults.pick(3))%4;}
 if(type==3)for(auto&v:g.y)v=labels.pick(4);
 if(type==7&&j>=4&&j<8)for(int i=0;i<32;i++)g.y[i]=(w[j-4].y[i]+2)%4;
 auto trials=[&](Trial&t,int role){
 auto cues=key.rng(role,h),ties=key.rng(role+1,h),buttons=key.rng(role+2,h);
 int focus=cues.pick(4);
 for(int i=0;i<64;i++){
 int x;
 do{x=cues.pick(32);
 if(cues.pick(4)==0)x=(x&19)+4*((focus+i/16)%4);
 }while(type==1&&((x/4)%4==rareB)&&cues.pick(6)!=0);
 t.x[i]=x;t.tie[i]=ties.pick(24);t.random[i]=buttons.pick(4);}
 };
 trials(g.live,10);trials(g.ret,13);trials(g.common,16);
 auto a=key.rng(19,h),b=key.rng(20,h);for(int i=0;i<32;i++){g.eval[i]=a.pick(24);g.fresh[i]=b.pick(24);}
 }}
};
const auto ties=[](){array<D,24> t;D a={0,1,2,3};int k=0;do{t[k++]=a;}while(next_permutation(a.begin(),a.end()));return t;}();
using Mask=array<B,32>;
struct Evidence{
 array<Mask,8> past{};int size=0,at=0;
 void add(Mask b){past[at]=b;at=(at+1)%8;size=min(size+1,8);}
};
using Matrix=array<array<int,32>,32>;
Matrix affinities(const Evidence&ev,int mode){
 Matrix q{};
 // Conditional residual of tool vs uniform, given all the successes and exclusions at a cue.
 for(int m=0;m<ev.size;m++){
 auto&h=ev.past[m];
 for(int i=0;i<32;i++)if(h[i]!=15)for(int j=0;j<i;j++)if(h[j]!=15){
 int a=__builtin_popcount(h[i]),b=__builtin_popcount(h[j]),c=__builtin_popcount(h[i]&h[j]);
 int score=(4*c-a*b)*36/(a*b);
 if(mode==1&&(a>1||b>1))score=0;
 if(mode==2)score=(4*c-a*b)*12;
 q[i][j]+=score;q[j][i]+=score;}}
 return q;}
long objective(const Matrix&q,const Map&m){long total=0;for(int i=0;i<32;i++)for(int j=0;j<i;j++)if(m[i]==m[j])total+=q[i][j];return total;}
Map discover(const Matrix&q,Map prior,Random r){
 Map top=canonical(prior);long high=objective(q,top);
 for(int restart=0;restart<8;restart++){
 Map m=restart?shuffleMap({r.next()}):prior;
 int sums[32][4]{};for(int i=0;i<32;i++)for(int j=0;j<32;j++)sums[i][m[j]]+=q[i][j];
 for(int step=0;step<64;step++){
 int maxdelta=0,x=-1,y=-1;
 for(int i=1;i<32;i++)for(int j=0;j<i;j++)if(m[i]!=m[j]){
 int delta=sums[i][m[j]]-sums[i][m[i]]+sums[j][m[i]]-sums[j][m[j]]-2*q[i][j];
 if(delta>maxdelta)maxdelta=delta,x=i,y=j;}
 if(x<0)break;
 for(int i=0;i<32;i++){int u=q[i][x]-q[i][y];sums[i][m[x]]-=u;sums[i][m[y]]+=u;}
 swap(m[x],m[y]);}
 auto t=objective(q,m);if(t>high)top=canonical(m),high=t;}
 return top;}
