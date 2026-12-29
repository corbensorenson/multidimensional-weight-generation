#pragma once
#include "play.hpp"
struct Meter{
 map<string,V> rows;
 void add(const string&key,const V&data){
 auto&v=rows[key];if(!v.size())v.resize(data.size());
 check(v.size()==data.size(),"shape");for(size_t i=0;i<v.size();i++)v[i]+=data[i];}
 void show(int id,int starts,int type){
 for(auto&v:rows){cout<<type<<" "<<id<<" "<<v.first<<" "<<starts;
 for(auto x:v.second){cout<<" "<<x;}cout<<"\n";}}
};
struct Fork{
 Map m;Config cfg;char id;
};
void causal(const Course&train,const Key&key,Meter&out,bool demo=false){
 Map init=priorMap(0),curr=init,freeze=init,shuffled=init,random=init;
 Evidence e,other;auto rng=key.rng(33);Map alternate=init;
 int combos=0;
 for(int g=0;g<8;g++){
 auto&z=train.w[g];Slot paid;paid.start(0,init,'G');
 for(int i=0;i<64;i++){
 int x=z.common.x[i],a=z.common.random[i];paid.write(x,a,z.y[x]==a);}
 auto swapped=paid.history();auto donor=key.rng(37,g);donor.shuffle(swapped);other.add(swapped);alternate=discover(affinities(other,2),alternate,key.rng(38,g));e.add(paid.history());auto q=affinities(e,2);auto old=curr;
 curr=discover(q,curr,{rng.next()});if(g==0)freeze=curr;
 shuffled=permute(curr,key.rng(34)); // identical permutation across predecessors
 auto last=random;random=coupled(old,curr,random,key.rng(35,g));check(distance(last,random)==distance(old,curr),"edits");
 if(g==0||g==2)continue;
 auto&t=train.w[g+1];int depth=g+1;
 auto prior=key.rng(36,g);
 Map rand=shuffleMap(prior);
 vector<Fork> fs={{curr,{'G',2},'G'},{init,{'F'},'F'},{freeze,{'H'},'H'},{shuffled,{'G'},'D'},{random,{'G'},'R'},{rand,{'G'},'J'},{init,{'Y',1},'Y'},{curr,{'N'},'N'},{init,{'E'},'E'},{alternate,{'G'},'U'}};
 string stem="T"+to_string(depth);
 int cue=t.live.x[0],first=t.live.tie[0],a0=ties[first][0],y0=t.y[cue]==a0;
 // Equality for both positive and negative evidence, even when the first chosen tool misses.
 int changed=0,signs=0,unrelated=0,related=0;
 for(int k=0;k<32;k++)if(k!=cue){
 int before=init[cue]==init[k]?3:-1,after=curr[cue]==curr[k]?3:-1;
 changed+=before!=after;signs+=before*after<0;
 unrelated+=train.truth[k]!=train.truth[cue]&&after>0;related+=train.truth[k]==train.truth[cue]&&after>0;}
 int collision=0,agree=0;
 for(int i=0;i<32;i++)for(int j=0;j<i;j++)if(curr[i]==curr[j]){collision++;agree+=train.truth[i]==train.truth[j];}
 check(collision==112,"degree");
 int demoed=0;D zero{};int firstDelta=0,firstAct=0;
 Slot x0,x1;x0.start(0,init,'G');x1.start(0,curr,'G');
 x0.write(cue,a0,y0);x1.write(cue,a0,y0);
 for(int k=1;k<64;k++){
 int x=t.live.x[k],tie=t.live.tie[k];if(cue==x)continue;
 int h=x0.predict(x,tie,{'G'}),u=x1.predict(x,tie,{'G'});
 if(!firstDelta&&x0.logits(x,{'G'})!=x1.logits(x,{'G'}))firstDelta=k;
 if(h!=u&&!firstAct){firstAct=k;
 if(demo&&demoed==0){
 cout<<"EX "<<depth<<" "<<cue<<" "<<a0<<" "<<y0<<" "<<x<<" "<<tie<<" "<<int(init[cue])<<" "<<int(init[x])<<" "<<int(curr[cue])<<" "<<int(curr[x])<<" "<<x0.logits(x,{'G'})[a0]<<" "<<x1.logits(x,{'G'})[a0]<<" "<<h<<" "<<u<<" "<<(t.y[x]==h)<<" "<<(t.y[x]==u)<<" "<<k<<"\n";demoed++;}}
 }
 out.add(stem+"I",{double(distance(curr,init)),double(distance(curr,old)),double(changed),double(signs),double(related),double(unrelated),double(agree),double(firstDelta),double(firstAct),double(firstAct!=0)});
 for(auto f:fs){
 Slot live,matched;live.start(0,f.m,f.cfg.kind);matched=live;
 for(int x=0;x<32;x++)check(live.logits(x,f.cfg)==zero,"hidden state");
 check(live.predict(cue,first,f.cfg)==a0,"first tie");
 V r(29);int seen[32]={};int nextDelta=0;
 for(int k=0;k<64;k++){
 int x=t.live.x[k],a=live.predict(x,t.live.tie[k],f.cfg);bool y=t.y[x]==a;
 if(k==0)check(x==cue&&a==a0&&y==y0,"first event");else if(x!=cue&&a!=ties[t.live.tie[k]][0]&&!nextDelta)nextDelta=k;
 for(int l=0;l<7;l++)r[l]+=(k<(1<<l))&&y;
 r[7+2*(k>=16)]+=y&&!seen[x];r[8+2*(k>=16)]+=!seen[x];seen[x]++;
 live.write(x,a,y);
 }
 int known[32]={};
 for(int k=0;k<16;k++){
 int x=t.common.x[k],a=t.common.random[k],good=t.y[x]==a;
 matched.write(x,a,good);known[x]++;
 if(k==0||k==3||k==7||k==15){
 int j=k==0?0:k==3?1:k==7?2:3;
 for(int i=0;i<32;i++)if(!known[i]){
 auto h=matched.predict(i,t.eval[i],f.cfg);bool right=t.y[i]==h;
 auto scores=matched.logits(i,f.cfg);int high=*max_element(scores.begin(),scores.end());
 double tau=f.id=='Y'?.25/128.:.25;double total=0;for(int v:scores)total+=exp(tau*(v-high));
 r[11+4*j]+=right;r[12+4*j]++;r[13+4*j]+=log(total)+tau*(high-scores[t.y[i]]);
 r[14+4*j]+=right-(ties[t.eval[i]][0]==t.y[i]);}
 }}
 r[27]=nextDelta;r[28]=1;out.add(stem+f.id,r);
 if(depth>=4&&depth<8)out.add(string("TX")+f.id,r);
 }
 combos++;}
 check(combos==6,"depths");
}
