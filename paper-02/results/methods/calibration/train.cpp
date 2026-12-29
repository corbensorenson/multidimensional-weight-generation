#include "io.hpp"
void target(Packet&p,const Stream&w,const vector<X>&q){
 Model m=mapping(p),map=basis(m,p.a);auto d=diag(m,p.a);
 State s(m,'m',.055);
 double cost=0;
 for(int i=0;i<=32;i++){
   double t=cpu();
   const auto &rows=i?w.batches[i-1]:w.old;
   if(p.a!=5)demand(s.update(rows,!i),"target step");
   else{
     for(auto r:rows)add(s.hist,s.target,trig(small,r.x),r,true,r.x);
     s.count+=rows.size();auto M=gram(s.hist,D,true);
     for(int j=0;j<D;j++)M[j*D+j]+=.055*d[j];
     demand(factor(M,D),"diagonal target");s.head=solve(M,s.target);
   }
   cost+=cpu()-t;
   if(i==16||i==32){
     auto bytes=s.pack();s=State::reload(bytes);
     demand(bytes==s.pack()&&s.count==16+4*i,"reload");p.bytes=bytes.size();
     if(p.a==5){d=diag(s.m,5);map=basis(s.m,5);}
   }
 }
 p.target=cost;copy_n(s.head.begin(),D,p.head);
 for(int i=0;i<320;i++){
   p.pred[i]=dot(s.head,features(map,q[i]));
   demand(isfinite(p.pred[i]),"prediction");
 }
}
void fit(Packet(&rows)[2],const vector<Episode>&bank,double gen){
 int a=rows[0].a;if(a==1||a==8)return;
 auto opt=option(a,rows[0].k);
 double start=cpu();
 Train t(a==2?'P':'H',key(rows[0].f,rows[0].u,22));
 if(a==5)fill(t.m.w.begin()+D,t.m.w.end(),0);
 Timer tm;
 while(!rows[0].steps||!rows[1].steps){
   update(t,a,bank[t.steps%360],opt,tm);
   if(t.steps%4)continue;
   double elapsed=cpu()-start+gen;
   for(int j:{0,1})if(j?t.steps&&!rows[j].steps&&elapsed>=allowance:t.steps==360){
     Packet&r=rows[j];r.steps=t.steps;r.seconds=elapsed;r.generation=gen;r.solveCPU=tm.seconds;
     r.solves=tm.solves;
     if(tm.solves){r.mean=tm.sum/tm.solves;r.lo=tm.lo;r.hi=tm.hi;}
     copy_n(t.m.w.begin()+D,12,r.map);
   }
 }
}
int main(int argc,char**argv){
 demand(argc==3,"arguments");int f=stoi(argv[1]);double limit=stod(argv[2]);
 demand(f>=2&&f<=4,"family");guard(limit);
 string dir="set"+to_string(f);
 demand(filesystem::create_directory(dir),"already started");
 Grid sel{};if(f>2)sel=settings();
 ofstream out(dir+"/pred",ios::binary),log(dir+"/cost");
 log<<setprecision(15);
 int count=0;
 for(int u=1;u<=(f==2?16:256);u++){
   guard(limit);vector<Episode>bank;double start=cpu();
   for(int j=0;j<360;j++)bank.push_back(episode(key(f,u,21,j)));
   double gen=cpu()-start;Stream w(f,u);auto q=points(w,f,u);
   for(int i=0;i<8;i++){
     int a=1+(i+u-1)%8;
     for(int l=0;l<(f==2&&a!=1&&a!=8?12:1);l++){
       int k=f==2?l:sel[a];Packet rows[2]{};
       for(int j:{0,1}){auto &r=rows[j];r.f=f;r.u=u;r.a=a;r.k=k;r.ep=j;}
       fit(rows,bank,gen);
       for(auto&r:rows){
         target(r,w,q);
         out.write((char*)&r,sizeof r);count++;
         log<<f<<' '<<u<<' '<<a<<' '<<k<<' '<<r.ep<<' '<<r.steps<<' '<<r.generation<<' '<<r.seconds<<' '<<r.solveCPU<<' '<<r.solves<<' '<<r.mean<<' '<<r.lo<<' '<<r.hi<<' '<<r.target<<' '<<r.bytes<<'\n';
       }
       guard(limit);
     }
   }
   out.flush();log.flush();demand(log&&out,"save");
   cout<<f<<" "<<u<<" "<<count<<" "<<cpu()<<endl;
 }
 demand(count==countRows(f),"missing packets");
}

