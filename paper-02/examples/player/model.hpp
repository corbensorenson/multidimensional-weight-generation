#pragma once
#include "orchard.hpp"
using Weights=array<float,128>;
struct Config{char kind;int param=0;int cap=16384;};
struct Slot{
 U key=0;Map map{};Weights local{};array<float,20> sums{};
 // Alternative learners read one extra implementation-specific payload only.
 vector<float> outputs;vector<int8_t> kernel;
 void start(U id,Map a,char c,const Matrix* q=nullptr){
 key=id;map=a;local.fill(0);sums.fill(0);outputs.clear();kernel.clear();
 if(c=='N')outputs.assign(128,0);
 if(c=='K'||c=='C'||c=='W'){
 kernel.assign(1024,0);
 if(q)for(int i=0;i<32;i++)for(int j=0;j<32;j++)if(i!=j)kernel[i*32+j]=int8_t(clamp((*q)[i][j]/12,-120,120));}}
 B possible(int i)const{
 B mask=15;for(int a=0;a<4;a++){int u=local[4*i+a];if(u>0)return 1<<a;if(u<0)mask^=1<<a;}return mask?mask:15;}
 Mask history()const{Mask b{};for(int i=0;i<32;i++)b[i]=possible(i);return b;}
 void retie(Map m){
 map=m;sums.fill(0);
 for(int i=0;i<32;i++)for(int a=0;a<4;a++){
 sums[4*map[i]+a]+=local[4*i+a];sums[16+a]+=local[4*i+a];}}
 void write(int i,int a,int reward){
 float v=reward?1:-1;
 // Fixed evidence is linear across a game. No side labels.
 local[4*i+a]+=v;sums[4*map[i]+a]+=v;sums[16+a]+=v;
 if(!outputs.empty())for(int j=0;j<32;j++)outputs[4*j+a]+=v*(map[j]==map[i]?3:-1);}
 D logits(int i,Config cfg)const{
 D y{};int p=cfg.param;char c=cfg.kind;
 if(c=='E')return y;
 if(c=='K'||c=='W'||c=='C'||c=='A'){
 for(int j=0;j<32;j++)if(j!=i){
 int link;
 if(c=='A'){
 int same=((j&3)==(i&3))+((j&12)==(i&12))+((j&16)==(i&16));
 link=p==0?same-1:p==1?int(same==2):same;
 }else{
 int r=kernel[i*32+j];link=p==0?r:p==1?max(0,r):int(r>0)-int(r<0);}
 for(int a=0;a<4;a++)if(local[4*j+a])y[a]+=link*((local[4*j+a]>0)?1:-1);}
 return y;}
 for(int a=0;a<4;a++){
 int h=4*int(sums[4*map[i]+a])-int(sums[16+a]);
 if(c=='N')h=int(outputs[4*i+a]);
 if(c=='Y')h=p==1?h*int(128/(1+abs(sums[4*map[i]+a]))):p==2?h*int(128/(1+abs(sums[16+a]))):h*2;
 y[a]=h;}
 return y;}
 int predict(int i,int tie,Config cfg)const{
 B b=possible(i);if((b&(b-1))==0)return __builtin_ctz(b);
 auto q=logits(i,cfg);int best=-1;for(int a:ties[tie])if((b>>a)&1)if(best==-1||q[a]>q[best])best=a;
 return best;}
};
Map priorMap(int param){
 Map m;for(int i=0;i<32;i++)m[i]=param==0?i%4:param==1?(i/4)%4:((i%4)+((i/4)%4)+2*(i/16))%4;
 return canonical(m);}
struct Player{
 Config cfg;U stream=0;int pos=0,round=0,revisions=0,changes=0,evicted=0;Map geometry=priorMap(0);
 Evidence e;vector<Slot> bank;int maxSlots;
 int sizePer()const{return 632+512*(cfg.kind=='N')+1024*(cfg.kind=='K'||cfg.kind=='W'||cfg.kind=='C');}
 static constexpr int header=4+1+4*10+8+32+256+8;
 Player(Config c,U s,int init=0):cfg(c),stream(s),geometry(priorMap(init)){
 maxSlots=(c.cap-header)/sizePer();check(maxSlots>0,"budget");bank.reserve(maxSlots);}
 int live()const{int n=sizeof(Player)+bank.capacity()*sizeof(Slot);for(auto&b:bank)n+=4*b.outputs.capacity()+b.kernel.capacity();return n;}
 int index(U key)const{if(key)for(int j=0;j<int(bank.size());j++)if(bank[j].key==key)return j;return -1;}
 int open(U key){
 int j=index(key);if(j>=0)return j;
 if(int(bank.size())<maxSlots){j=bank.size();bank.emplace_back();}
 else{j=pos;pos=(pos+1)%maxSlots;evicted++;}
 char c=cfg.kind;
 if(c=='K'||c=='C'||c=='W'){auto sims=affinities(e,c=='C'?1:0);bank[j].start(key,geometry,c,&sims); if(c=='W')ensemble(bank[j]);}
 else bank[j].start(key,geometry,c);
 return j;}
#include "wide.inc"
 void finish(int j){
 round++;char c=cfg.kind;
 e.add(bank[j].history());
 if(string("EAYFKWC").find(c)!=string::npos||(c=='H'&&round>1))return;
 auto rng=Random{stream};stream=rng.next();auto original=geometry;
 auto q=affinities(e,cfg.param);
 auto neo=discover(q,geometry,rng);if(c=='R')neo=coupled(geometry,neo,geometry,{mix(stream)});
 if(c=='D')neo=permute(neo,{mix(stream)});
 changes+=distance(original,neo);revisions+=original!=neo;geometry=neo;
 if(c=='L')for(auto&v:bank)v.retie(geometry);}
 Bytes save()const;
 static Player load(const Bytes&b);
};
struct Cursor{
 Bytes&b;bool read;size_t at=0;
 template<class T> void one(T&v){
 if(read){check(at+sizeof(T)<=b.size(),"short");memcpy(&v,b.data()+at,sizeof v);}
 else{auto k=(const B*)&v;b.insert(b.end(),k,k+sizeof v);}at+=sizeof v;}
 template<class T>void arr(T&v){for(auto&x:v)one(x);}
 void fields(Player&p){
 int magic=0x152be112;one(magic);check(magic==0x152be112,"stale");
 one(p.cfg.kind);one(p.cfg.param);one(p.cfg.cap);one(p.stream);
 one(p.pos);one(p.round);one(p.revisions);one(p.changes);one(p.evicted);one(p.e.at);one(p.e.size);
 arr(p.geometry);for(auto&m:p.e.past)arr(m);
 int n=p.bank.size();one(n);
 if(read){check(p.cfg.cap<=65536&&p.cfg.cap>=4096,"limit");p.maxSlots=(p.cfg.cap-Player::header)/p.sizePer();
 check(n>=0&&n<=p.maxSlots&&p.e.at>=0&&p.e.at<8&&p.e.size<=8&&p.e.size>=0&&p.pos>=0&&p.pos<p.maxSlots,"extent");
 p.bank.clear();p.bank.reserve(p.maxSlots);p.bank.resize(n);}
 for(auto&s:p.bank){if(read)s.start(0,{},p.cfg.kind);
 one(s.key);arr(s.map);arr(s.local);arr(s.sums);arr(s.outputs);arr(s.kernel);}
 U seal=hashBytes(b.data(),at),given=seal;one(given);check(given==seal&&at==b.size(),"corrupt");}
};
Bytes Player::save()const{
 Bytes b;b.reserve(header+4+sizePer()*bank.size());Cursor c{b,false};c.fields(const_cast<Player&>(*this));
 check(int(b.size())==header+sizePer()*int(bank.size())&&int(b.size())<=cfg.cap,"size");return b;}
Player Player::load(const Bytes&state){Player p({'G',0,4096},0);Bytes b=state;Cursor c{b,true};c.fields(p);return p;}
