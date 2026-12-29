#include "io.hpp"
#include <unordered_set>
int main(){
 guard(30);cout<<setprecision(13);
 // The 205 prefix is disjoint from every original 105 packed seed.
 unordered_set<U> seeds;
 ofstream roster("roster");demand(roster.good(),"roster");
 auto note=[&](int f,int u,int r,int j=0){
   U x=key(f,u,r,j);demand(x!=mix((105ULL<<56)+(U(f)<<48)+(U(u)<<30)+(U(r)<<20)+j)&&seeds.insert(x).second,"seed");
 };
 for(int f:{2,3,4})for(int u=1;u<=(f==2?16:256);u++){
   for(int j=0;j<360;j++)note(f,u,21,j);
   for(int j:{1,2,3,22})note(f,u,j);
   for(int j=0;j<4;j++)note(f,u,4,j);
   for(int j=1;j<=32;j++){note(f,u,5,j);note(f,u,6,j);}
   for(int j=0;j<40;j++)note(f,u,10,j);
   roster<<f<<" "<<u<<" "<<key(f,u,21,0)<<" "<<key(f,u,21,359)<<" "<<key(f,u,22)<<" "<<key(f,u,1)<<" "<<key(f,u,10)<<"\n";
 }
 cout<<"unique "<<seeds.size()<<endl;
 auto e=episode(key(1,998,21,1));
 Stream w(1,998);auto q=queries(w,1,998);auto coords=points(w,1,998);
 for(int i=0;i<320;i++)demand(q[i].x.a==coords[i].a&&q[i].x.b==coords[i].b,"angles");
 for(int arm=2;arm<=7;arm++){
   Train a(arm==2?'P':'H',key(1,998,22));for(double&x:a.m.w)x*=35;
   Timer timer;V g(47),sink(47);
   double rho=.055/64;double val=loss(arm,a.m,e,rho,g,timer);
   double err=0;
   for(int j=0;j<47;j++){
     double x=a.m.w[j],h=1e-6;a.m.w[j]=x+h;
     double right=loss(arm,a.m,e,rho,sink,timer);a.m.w[j]=x-h;
     double left=loss(arm,a.m,e,rho,sink,timer);a.m.w[j]=x;
     double d=(right-left)/(2*h);
     demand(isfinite(d)&&isfinite(g[j]),"gradient");
     err=max(err,abs(d-g[j])/(1+abs(g[j])));
   }
   cout<<arm<<" "<<val<<" derivative "<<err<<endl;
   demand(err<2e-6,"central difference");
   if(arm==4){
     double mass=0;for(auto r:e.s)mass+=r.weight;
     double v=objective(a.m,e,rho*mass,sink,true);
     demand(abs(v-val)<1e-10,"legacy value");
     for(int j=0;j<47;j++)demand(abs(sink[j]-g[j])<1e-9,"legacy gradient");
   }
   if(arm==5)demand(abs(accumulate(g.begin()+35,g.end(),0.))<1e-10,"normalization");
 }
 guard(30);
}
