#include "loss.hpp"
struct Packet{
 int f,u,a,k,ep,steps,bytes,solves;
 double generation,seconds,solveCPU,target,mean,lo,hi;
 double map[12],head[D],pred[320];
};
static_assert(sizeof(Packet)==3024);
vector<X> points(const Stream&w,int f,int u){
 vector<X>x;
 for(int i=0;i<40;i++){
   X c=i<36?w.patches[i]:w.near[i-36];RNG rng{key(f,u,10,i)};
   for(int j=0;j<8;j++){
     x.push_back({c.a+.19*rng.r(),c.b+.19*rng.r()});
     rng.n();rng.r();
   }
 }
 return x;
}
Rows queries(const Stream&w,int f,int u){
 Rows d;
 for(int i=0;i<40;i++)
   append(d,w.device.patch(i<36?w.patches[i]:w.near[i-36],key(f,u,10,i),8,.19));
 return d;
}
Model mapping(const Packet&p){
 Model m(p.a==1?'F':p.a==8?'K':'H');
 if(m.warp())copy_n(p.map,12,m.w.begin()+D);
 return m;
}
int countRows(int f){return f==2?16*(6*12+2)*2:256*8*2;}
using Grid=array<int,9>;
Grid settings(){
 Grid ix{};ifstream in("choice");int a,k;
 for(int j=2;j<=7;j++){demand(bool(in>>a>>k)&&a==j&&k>=0&&k<12,"choice");ix[a]=k;}
 demand(ix[6]==ix[7],"paired setting");return ix;
}

