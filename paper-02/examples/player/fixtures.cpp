#include "fork.hpp"
int main(){
 Key k{4,0,0};Course w(k,0,9);Meter out;
 causal(w,k,out,true);
 cout<<"header "<<Player::header<<" slot "<<sizeof(Slot)<<" structure "<<sizeof(Player)<<"\n";
 int equal=0,steps=0,bad=0,restored=0;
 for(int i=0;i<12;i++){
 Key b{4,1+i,i};Course t(b,i%2,9);Player p({'G',2},b.rng(25).next()),ordinary({'N',2},b.rng(25).next());
 for(auto&z:t.w){
 int h=p.open(z.badge);int j=ordinary.open(z.badge);
 for(int step=0;step<64;step++){
 int x=z.live.x[step],tie=z.live.tie[step];auto&s=p.bank[h];auto&q=ordinary.bank[j];
 auto before=s;int a=s.predict(x,tie,p.cfg),aa=q.predict(x,tie,ordinary.cfg);
 check(a==aa,"alternate");
 for(int possible=0;possible<4;possible++){
 int hit=a==possible;Slot copy=before;copy.write(x,a,hit);
 for(int latent=0;latent<4;latent++)if((a==latent)==hit){
 Slot dup=before;dup.write(x,a,a==latent);check(dup.local==copy.local&&dup.sums==copy.sums,"leak");}}
 int y=z.y[x]==a;s.write(x,a,y);q.write(x,a,y);steps++;
 for(int l=0;l<32;l++){
 auto direct=before.logits(l,p.cfg);direct[a]+=(y?1:-1)*(s.map[l]==s.map[x]?3:-1);
 check(s.logits(l,p.cfg)==direct&&direct==q.logits(l,ordinary.cfg),"influence");equal++;
 }
 if(step==15){auto save=p.save();auto cold=Player::load(save);check(cold.bank[h].predict(x,tie,cold.cfg)==s.predict(x,tie,p.cfg),"mid");restored++;}
 }
 p.finish(h);ordinary.finish(j);check(p.geometry==ordinary.geometry,"future");
 auto state=p.save();auto cold=Player::load(state);auto next=t.w[(h+1)%9];int a=cold.open(next.badge);auto l=p;
 int y=l.open(next.badge);for(int i0=0;i0<8;i0++){int x=next.live.x[i0],tie=next.live.tie[i0];int v=l.bank[y].predict(x,tie,l.cfg);check(v==cold.bank[a].predict(x,tie,cold.cfg),"after reload");cold.bank[a].write(x,v,v==next.y[x]);l.bank[y].write(x,v,v==next.y[x]);}
 cold.finish(a);l.finish(y);check(l.save()==cold.save()&&p.save()==state,"rollback");restored++;
 for(int v:{0,1,2,3}){auto altered=state;if(v==0)altered.pop_back();if(v==1)altered[122]^=3;if(v==2)altered[0]^=2;if(v==3)altered.push_back(0);
 bool refused=false;try{auto temp=Player::load(altered);(void)temp;}catch(...){refused=true;}check(refused,"state");bad++;}
 }
 }
 int chance=0,solved=0,active=0;
 for(int y=0;y<4;y++)for(int tie=0;tie<24;tie++){
 Slot s;s.start(0,priorMap(0),'G');
 for(int move=0;move<5;move++){
 int a=s.predict(2,tie,{'G'});if(move==0)chance+=y==a;if(move==4)solved+=y==a;s.write(2,a,y==a);}
 }
 check(chance==24&&solved==96,"success");
 for(int x=0;x<32;x++)for(int a=0;a<4;a++)active+=w.w[0].y[x]==a;
 check(active==32,"correct set");
 cout<<steps<<" paid "<<equal<<" four-logit equalities "<<restored<<" resumptions "<<bad<<" refusals "<<chance<<" chance "<<solved<<" solved of 96\n";
 // Independent illustrative predecessor and its fate.
 Player p({'G',2},k.rng(25).next());Slot old;int oldx=-1,oldtie=0,oldans=-1;
 for(int j=0;j<8;j++){
 auto&z=w.w[j];int h=p.open(z.badge);auto&s=p.bank[h];
 if(j==4){
 int i=z.live.x[0],a=s.predict(i,z.live.tie[0],p.cfg),result=a==z.y[i];
 auto one=s;one.write(i,a,result);Slot baseline;baseline.start(1,priorMap(0),'G');baseline.write(i,a,result);
 for(int r=1;r<64;r++){
 int x=z.live.x[r],tie=z.live.tie[r];int t=one.predict(x,tie,p.cfg),f=baseline.predict(x,tie,p.cfg);if(x!=i&&f!=t){
 cout<<"case "<<i<<" "<<a<<" "<<result<<" "<<x<<" "<<tie<<" "<<int(baseline.map[i])<<" "<<int(baseline.map[x])<<" "<<int(one.map[i])<<" "<<int(one.map[x])<<" "<<baseline.logits(x,p.cfg)[a]<<" "<<one.logits(x,p.cfg)[a]<<" "<<f<<" "<<t<<" "<<int(z.y[x])<<" "<<r<<"\n";break;}}
 }
 for(int r=0;r<64;r++){int x=z.live.x[r],a=s.predict(x,z.live.tie[r],p.cfg);s.write(x,a,a==z.y[x]);}
 if(!j){old=s;for(int x=0;x<32;x++)if(s.predict(x,z.eval[x],p.cfg)==z.y[x]){oldx=x;oldtie=z.eval[x];oldans=z.y[x];break;}}
 p.finish(h);
 }
 auto after=Player::load(p.save());auto&g=after.bank[after.index(w.w[0].badge)];
 cout<<"old "<<oldx<<" "<<oldtie<<" "<<oldans<<" "<<g.predict(oldx,oldtie,p.cfg)<<" "<<distance(old.map,g.map)<<"\n";
}
