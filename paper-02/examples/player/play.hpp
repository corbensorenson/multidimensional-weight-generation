#pragma once
#include "model.hpp"
double wall(){return chrono::duration<double>(chrono::steady_clock::now().time_since_epoch()).count()*1e6;}
struct Stats{
 long curve[7]{},ret[7]{},num=0,played=0,writes=0,spent=0,miss=0,all=0;
 long before=0,after=0,broken=0,repair=0,ever=0,rare=0,rareLoss=0,worst=0,fresh=0;
 long erased=0,moved=0,drift=0,oldnew=0,newold=0,oldold=0,newnew=0,stored=0,live=0,cold=0,revised=0,pairs=0,gross=0;
 long initial=0,trial=0,turn=0,turnHit=0,again=0,againHit=0;
 V latency;U trace=1;
};
void add(long*dst,int k,bool y){for(int t=0;t<7;t++)dst[t]+=y&&(k<(1<<t));}
using Answers=array<int,32>;
Answers readOnly(const Slot&s,Config c,const array<B,32>&t){
 Answers a;for(int j=0;j<32;j++)a[j]=s.predict(j,t[j],c);return a;}
int hits(const Answers&a,const World&w){int n=0;for(int i=0;i<32;i++)n+=a[i]==w.y[i];return n;}
struct Archive{Slot first;Answers orig{};array<bool,32> lost{};};
int changed(const Answers&a,const Answers&b){int n=0;for(int i=0;i<32;i++)n+=a[i]!=b[i];return n;}
Slot recall(const Player&p,U badge){
 int j=p.index(badge);if(j>=0)return p.bank[j];Slot s;s.start(badge,p.geometry,p.cfg.kind);return s;}
Stats play(const Course&w,Config cfg,int start,U seed,long budget=0,bool blind=false,bool detail=true){
 auto tick=clock();Player p(cfg,seed,start);Stats z;z.spent=clock()-tick;
 vector<Archive> past(w.n);double last=0;
 for(int game=0;game<w.n;game++){
 auto&world=w.w[game];U badge=blind?0:world.badge;
 if(cfg.kind=='X'){tick=clock();p=Player(cfg,seed,start);z.spent+=clock()-tick;}
 bool target=game>=4;z.num+=target;
 auto live=[&](){return !budget||z.spent<budget;};int idx=-1;
 if(live()){tick=clock();idx=p.open(badge);z.spent+=clock()-tick;}
 bool seen[32]={};last=0;
 for(int k=0;k<64;k++){
 int x=world.live.x[k],a=0;bool learn=live();
 if(learn){tick=clock();a=p.bank[idx].predict(x,world.live.tie[k],cfg);z.spent+=clock()-tick;
 if(!live())learn=false,a=0;}
 double done=wall();if(last>0)z.latency.push_back(done-last);
 bool win=world.y[x]==a;z.played++;z.all+=win;
 z.trace=mix(z.trace+13*a+win+64*x);
 if(target){
 add(z.curve,k,win);
 if(seen[x])z.again++,z.againHit+=win;else z.turn++,z.turnHit+=win;
 seen[x]=true;}
 if(learn){last=wall();tick=clock();p.bank[idx].write(x,a,win);z.spent+=clock()-tick;z.writes++;}
 else z.miss++,last=0;
 }
 if(detail&&idx>=0){past[game].first=p.bank[idx];past[game].orig=readOnly(past[game].first,cfg,world.eval);}
 if(live()&&idx>=0){tick=clock();p.finish(idx);z.spent+=clock()-tick;}
 if(!detail)continue;
 auto packet=p.save();auto mark=clock();auto restored=Player::load(packet);z.cold+=clock()-mark;
 check(restored.save()==packet,"reload");
 for(int h=0;h<=game;h++){
 auto&entry=past[h];auto&old=w.w[h];
 Slot s=recall(p,blind?0:old.badge);auto a=readOnly(s,cfg,old.eval);
 auto b=readOnly(recall(restored,blind?0:old.badge),cfg,old.eval);check(a==b,"old cold");
 for(int i=0;i<32;i++)if(entry.orig[i]==old.y[i]&&a[i]!=old.y[i])entry.lost[i]=true;
 if(h==game)z.moved+=changed(entry.orig,a);
 else z.drift+=changed(entry.orig,a);
 if(game==w.n-1&&h<game){
 int n0=hits(entry.orig,old),n1=hits(a,old);z.before+=n0;z.after+=n1;z.worst=max(z.worst,long(n0-n1));z.fresh+=hits(readOnly(s,cfg,old.fresh),old);
 for(int i=0;i<32;i++){
 bool r=entry.orig[i]==old.y[i],t=a[i]==old.y[i];z.broken+=r&&!t;z.repair+=!r&&t;z.ever+=entry.lost[i];
 if((i/4)%4==old.rare){z.rare+=r;z.rareLoss+=r&&!t;}}
 if(blind||p.index(old.badge)<0){z.erased++;continue;}
 Slot orig=entry.first;
 Slot on=s;on.map=orig.map;Slot no=orig;no.map=s.map;
 if(cfg.kind=='L'||cfg.kind=='G'){
 z.oldnew+=hits(readOnly(on,cfg,old.eval),old);
 z.newold+=hits(readOnly(no,cfg,old.eval),old);
 z.oldold+=n0;z.newnew+=n1;}
 }}
 if(cfg.kind!='X'&&game==w.n-1)check(p.save()==packet,"inspection mutation");
 }
 z.stored=p.save().size();z.live=p.live();z.revised=p.revisions;z.pairs=p.changes;z.gross=p.evicted;
 if(detail){
 for(int h=0;h<w.n-1;h++){
 auto&old=w.w[h];auto loaded=Player::load(p.save());if(cfg.kind=='X')loaded=Player(cfg,seed,start);
 int j=loaded.open(blind?0:old.badge);
 auto&s=loaded.bank[j];
 for(int k=0;k<64;k++){int i=old.ret.x[k],a=s.predict(i,old.ret.tie[k],cfg);bool y=a==old.y[i];add(z.ret,k,y);s.write(i,a,y);}
 }
 z.initial=past[0].orig[0];z.trial=w.n;}
 return z;}
void emit(const Stats&z){
 for(auto v:z.curve)cout<<" "<<v;
 for(auto v:z.ret)cout<<" "<<v;
 for(auto v:{z.num,z.played,z.writes,z.spent,z.miss,z.all,z.before,z.after,z.broken,z.repair,z.ever,z.rare,z.rareLoss,z.worst,z.fresh,z.erased,z.moved,z.drift,z.oldnew,z.newold,z.oldold,z.newnew,z.stored,z.live,z.cold,z.revised,z.pairs,z.gross,z.turn,z.turnHit,z.again,z.againHit})cout<<" "<<v;
 auto t=z.latency;sort(t.begin(),t.end());for(double q:{.5,.95,.99,1.})cout<<" "<<(t.size()?t[int(q*(t.size()-1))]:0.);
 cout<<" "<<z.trace<<"\n";}
