#include "fork.hpp"
using Arms=vector<pair<string,Config>>;
const Arms full={{"G",{'G',2}},{"F",{'F'}},{"H",{'H',2}},{"D",{'D',2}},{"R",{'R',2}},{"A",{'A'}},{"Y",{'Y',1}},{"K",{'K'}},{"C",{'C'}},{"W",{'W',0,65536}},{"N",{'N',2}},{"E",{'E'}},{"L",{'L',2}},{"X",{'X',2}},{"small",{'G',2,4096}},{"large",{'G',2,65536}}};
V collect(Stats&z){
 V a;for(long u:z.curve)a.push_back(u);for(long u:z.ret)a.push_back(u);
 for(long u:{z.num,z.played,z.writes,z.spent,z.miss,z.all,z.before,z.after,z.broken,z.repair,z.ever,z.rare,z.rareLoss,z.worst,z.fresh,z.erased,z.moved,z.drift,z.oldnew,z.newold,z.oldold,z.newnew,z.stored,z.live,z.cold,z.revised,z.pairs,z.gross,z.turn,z.turnHit,z.again,z.againHit})a.push_back(u);
 auto&t=z.latency;sort(t.begin(),t.end());for(double q:{.5,.95,.99,1.})a.push_back(t.empty()?0:t[int(q*(t.size()-1))]);
 return a;}
void lineup(const Course&w,Key key,const Arms&arms,Meter&out,const string&stage,long allowance,bool blind=false){
 auto schedule=arms;key.rng(47,stage[0]).shuffle(schedule);U a=0,b=0;bool pair=false;
 for(auto&pr:schedule){
 auto z=play(w,pr.second,0,key.rng(25).next(),allowance,blind,!allowance);
 if(pr.first=="N")b=z.trace,pair=true;
 if(pr.first=="G")a=z.trace;
 auto r=collect(z);out.add(stage+pr.first,r);}
 if(pair&&!allowance)check(a==b,"ordinary learner");}
void reversal(const Course&w,Key key,Meter&out,bool demo){
 for(auto cfg:Arms{{"G",{'G',2}},{"L",{'L',2}},{"E",{'E'}},{"K",{'K'}},{"W",{'W',0,65536}}}){
 Player p(cfg.second,key.rng(25).next());V m(18);
 auto&first=w.w[0];
 for(int j=0;j<10;j++){
 const auto&v=w.w[j];U key0=j>=8?first.badge:v.badge;
 int index=p.open(key0);auto&s=p.bank[index];
 if(j>=8){
 int high=hits(readOnly(s,cfg.second,first.eval),first);m[6*(j-8)]=high;}
 for(int k=0;k<64;k++){
 int x=v.live.x[k],a=s.predict(x,v.live.tie[k],cfg.second);
 int y=(j<8?v.y[x]:(first.y[x]+(j==8?2:0))%4)==a;
 if(j>=8){int start=6*(j-8);m[start+1]+=y*(k==0);m[start+2]+=y*(k<16);m[start+3]+=y;}
 s.write(x,a,y);}
 p.finish(index);
 if(j>=8){
 auto r=readOnly(s,cfg.second,first.eval);
 m[6*(j-8)+4]=hits(r,first);
 for(int i=0;i<32;i++)m[6*(j-8)+5]+=r[i]==(first.y[i]+2)%4;}
 }
 auto chances=key.rng(51);auto&v=w.w[10];auto&s=p.bank[p.open(v.badge)];
 for(int k=0;k<64;k++){int x=v.live.x[k],a=s.predict(x,v.live.tie[k],cfg.second);
 bool ok=chances.pick(4)==a;m[12]+=ok;m[13]+=ok*(k<16);s.write(x,a,ok);}
 out.add("V"+cfg.first,m);
 if(demo&&cfg.first=="G")cerr<<"reverse first "<<m[0]<<" after reversal "<<m[4]<<" restored "<<m[10]<<"\n";
 }}
void core(Key k,int family,int starts,int cap,Meter&out){
 for(int i=0;i<starts;i++){
 k.rep=i;Course w(k,family,9);
 causal(w,k,out);w.n=8;
 lineup(w,k,full,out,"P",0);
 lineup(w,k,full,out,"C",cap);
 lineup(w,k,{{"G",{'G',2}},{"F",{'F'}},{"N",{'N',2}},{"L",{'L',2}},{"E",{'E'}}},out,"B",0,true);
 }}
void longform(Key k,int family,int starts,Meter&out){
 for(int i=0;i<starts;i++){k.rep=i;Course w(k,family>=8?family-8:family,32);
 lineup(w,k,full,out,"P",0);
 lineup(w,k,{{"G",{'G',2}},{"E",{'E'}}},out,"B",0,true);
 causal(w,k,out);reversal(w,k,out,false);}}
int main(int argc,char**argv){
 check(argc==7&&CLOCKS_PER_SEC==1000000,"mode type from count starts cap");
 string mode=argv[1];int type=stoi(argv[2]),from=stoi(argv[3]),num=stoi(argv[4]),starts=stoi(argv[5]),cap=stoi(argv[6]);
 check(cap>0&&starts>0&&num>0,"positive");
 int split=type+6;bool price=mode=="price";bool small=type<2;
 if(price)split=3;else check(mode=="locked"&&type>=0&&type<=9,"stage");
 cout<<setprecision(14);
 for(int id=from;id<from+num;id++){
 Key k{split,id,0};Meter out;auto start=clock();
 if(small)core(k,type,starts,cap,out);
 else longform(k,type,starts,out);
 out.show(id,starts,type);
 cerr<<id<<" "<<type<<" "<<starts<<" "<<clock()-start<<endl;}
}
