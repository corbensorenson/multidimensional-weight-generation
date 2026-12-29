#include "rotary.hpp"
struct Model{
 char id;V w;
 int n()const{return id=='W'?63:35;}
 bool free()const{return id=='D'||id=='W'||id=='U';}
 bool pool()const{return id=='P'||id=='U';}
 bool compact()const{return !free();}
 int warp()const{return id=='F'||id=='K'?0:free()?3*(n()-1):12;}
 Model(char kind='H'):id(kind),w(warp()+n()){}
 int prior()const{return n();}
 const Lattice& table()const{return n()==35?small:full;}
};
using Phi=array<double,6>;
Phi lift(X x){return {sin(x.a),cos(x.a),sin(x.b),cos(x.b),sin(x.a+x.b),cos(x.a-x.b)};}
X phase(const Model&m,X x,Phi u){
 if(m.id=='K'||m.id=='E'){
  x={atan2(sin(x.a)+.20,cos(x.a)-.25)+.2*sin(x.b),
          atan2(sin(x.b)-.18,cos(x.b)+.2)-.18*sin(x.a)};
 }
 if(m.warp()==0||m.free())return x;
 for(int k=0;k<6;k++){x.a+=u[k]*m.w[m.n()+k];x.b+=u[k]*m.w[m.n()+6+k];}
 if(m.id=='S')x.a+=2*x.b;
 return x;
}
V features(const Model&m,X x,X*arg=nullptr){
 auto u=lift(x);auto y=phase(m,x,u);if(arg)*arg=y;
 auto&basis=m.table();
 if(!m.free())return trig(basis,y);
 V out(m.n());out[0]=1;
 for(int i=1;i<m.n();i+=2){
  double a=x.a*basis[i].i+x.b*basis[i].j;
  for(int k=0;k<6;k++)a+=u[k]*m.w[m.n()+(i/2)*6+k];
  out[i]=cos(a);out[i+1]=sin(a);
 }
 return out;
}
void back(const Model&m,X x,const V&f,const V&df,V&g){
 auto u=lift(x);double pa=0,pb=0;
 for(int i=1;i<m.n();i+=2){
  double z=df[i+1]*f[i]-df[i]*f[i+1];
  if(m.free()){for(int k=0;k<6;k++)g[m.n()+(i/2)*6+k]+=u[k]*z;}
  else {pa+=z*m.table()[i].i;pb+=z*m.table()[i].j;}
 }
 if(m.id=='S')pb+=2*pa;
 if(!m.free()&&m.warp())for(int k=0;k<6;k++){g[m.n()+k]+=u[k]*pa;g[m.n()+6+k]+=u[k]*pb;}
}
struct Episode{Rows s,old,fresh;};
Episode episode(U seed){
 RNG r{seed};Machine law(mix(seed));Episode e;
 for(int i=0;i<16;i++){
  X c{pi*r.r(),pi*r.r()};
  append(e.s,law.patch(c,mix(seed+10+i),4));
  append(i<4?e.old:e.fresh,law.patch(c,mix(seed+50+i),2));
 }
 return e;
}
double reg(int k){return (k&1)?.6:.055;}
double objective(const Model&m,const Episode&e,double lam,V&g,bool temporary=false){
 int n=m.n();V h(m.w.begin(),m.w.begin()+n),p=h,a;
 vector<V>fs;V gramdata(m.compact()?117:n*(n+1)/2),y(n);
 fill(g.begin(),g.end(),0.);
 for(auto r:e.s){
  X x;auto f=features(m,r.x,&x);fs.push_back(f);
  if(!m.pool())add(gramdata,y,f,r,m.compact(),x);
 }
 if(!m.pool()){
  a=gram(gramdata,n,m.compact());
  for(int i=0;i<n;i++){if(!temporary)y[i]+=lam*p[i];a[i*n+i]+=lam;}
  assert(factor(a,n));h=solve(a,y);
 }
 double total=0;V dh(n),df(n);
 for(int k=0;k<2;k++){
  auto &q=k?e.old:e.fresh;
  for(auto r:q){
   auto f=features(m,r.x);double u=dot(f,h)-r.y,v=dot(f,p)-r.y;
   double c=(k?.28:.60)/q.size(),z=m.pool()?0:.93;
   total+=c*(z*u*u+(1-z)*v*v);
   for(int i=0;i<n;i++){
    dh[i]+=2*c*z*u*f[i];g[i]+=2*c*(1-z)*v*f[i];
    df[i]=2*c*(z*u*h[i]+(1-z)*v*p[i]);
   }
   back(m,r.x,f,df,g);
  }
 }
 V adj=m.pool()?V(n):solve(a,dh);
 if(!temporary)for(int i=0;i<n;i++)g[i]+=lam*adj[i];
 for(size_t j=0;j<e.s.size();j++){
  auto r=e.s[j];auto &f=fs[j];double v=dot(f,p)-r.y,t=dot(f,h)-r.y,b=dot(f,adj),c=.12/e.s.size();
  total+=c*v*v;
  for(int i=0;i<n;i++){
   g[i]+=2*c*v*f[i];df[i]=2*c*v*p[i]-r.weight*(t*adj[i]+b*h[i]);
  }
  back(m,r.x,f,df,g);
 }
 return total;
}
struct Train{
 Model m;V v,s,g;int steps=0;
 Train(char id,U seed):m(id),v(m.w.size()),s(v),g(v){RNG r{seed};for(auto&x:m.w)x=.003*r.r();}
 void step(const Episode&e,int k,bool temporary=false){
  objective(m,e,reg(k),g,temporary);steps++;
  double lr=(k>=2?.008:.002)*sqrt(1-pow(.999,steps))/(1-pow(.9,steps));
  for(int i=0;i<(int)g.size();i++){
   v[i]=.9*v[i]+.1*g[i];s[i]=.999*s[i]+.001*g[i]*g[i];
   m.w[i]=clamp(m.w[i]-lr*v[i]/(sqrt(s[i])+1e-8),-.65,.65);
   assert(isfinite(m.w[i]));
  }
 }
};
