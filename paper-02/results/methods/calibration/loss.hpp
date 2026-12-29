#include "state.hpp"
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <filesystem>
#include <stdexcept>
void demand(bool ok,const string& why){if(!ok)throw runtime_error(why);}
constexpr int D=35;
constexpr double allowance=.0675;
struct Setting{double lr,rho;};
Setting option(int a,int k){
 static const double rates[]={.0005,.002,.008,.032,.00075,.001,.0015,.003,.004,.006,.012,.016};
 static const double penalties[]={.005,.055,.6};
 if(a==1||a==8)return {};
 return a==2?Setting{rates[k],0}:Setting{rates[k/3],penalties[k%3]/64};
}
int group(int j){return 3*abs(small[j].i)+abs(small[j].j);}
V diag(const Model&m,int arm){
 V t(D,1);if(arm==5){
   double sum=0;
   for(int j=0;j<D;j++)sum+=t[j]=exp(m.w[D+group(j)]);
   for(double &v:t)v*=D/sum;
 }
 return t;
}
Model basis(Model m,int a){
 if(a==5)m=Model('F');
 return m;
}
struct Timer{double seconds=0,lo=1e99,hi=0,sum=0;int solves=0;
 void record(double dt,double x){seconds+=dt;lo=min(lo,x);hi=max(hi,x);sum+=x;solves++;}
};
struct FitStats{
 V hist=V(117),y=V(D);
 double mass=0;
};
struct RowData{Row r; V phi,df;};
double loss(int a,const Model&m,const Episode&e,double rho,V&g,Timer&tm){
 if(a==2)return objective(m,e,0,g,true);
 fill(g.begin(),g.end(),0);
 auto model=basis(m,a);
 auto d=diag(m,a);
 bool folds=a>=6;
 V temp(m.w.begin(),m.w.begin()+D);
 RowData z[96];
 FitStats pair[3];
 double ans=0;
 for(int i=0;i<96;i++){
   int c=i/6,r=i%6;
   auto &b=z[i];
   b.r=r<4?e.s[4*c+r]:c<4?e.old[2*c+r-4]:e.fresh[2*(c-4)+r-4];
   X arg;b.phi=features(model,b.r.x,&arg);b.df.assign(D,0);
   if(folds||a==3||r<4){
     auto &s=pair[r/2];add(s.hist,s.y,b.phi,b.r,true,arg);s.mass+=b.r.weight;
   }
   if(!folds){
     double u=dot(temp,b.phi)-b.r.y;
     double w=r<4?.12/64:.07*(c<4?.28/8:.60/24);
     ans+=w*u*u;
     for(int j=0;j<D;j++){g[j]+=2*w*u*b.phi[j];b.df[j]+=2*w*u*temp[j];}
   }
 }
 for(int k=0;k<(folds?3:1);k++){
   int omit=folds?k:a==3?-1:2;
   FitStats s;
   for(int h=0;h<3;h++)if(h!=omit){
     s.mass+=pair[h].mass;
     for(int j=0;j<117;j++)s.hist[j]+=pair[h].hist[j];
     for(int j=0;j<D;j++)s.y[j]+=pair[h].y[j];
   }
   double lam=rho*s.mass;
   double begin=cpu();
   V M=gram(s.hist,D,true);
   for(int j=0;j<D;j++)M[j*D+j]+=lam*d[j];
   demand(factor(M,D),"source cholesky");
   V h=solve(M,s.y),dh(D);
   double dt=cpu()-begin;
   for(int i=0;i<96;i++){
     auto &b=z[i];bool inside=i%6/2!=omit;
     double w;
     if(a==3)w=.8184*b.r.weight/s.mass;
     else if(folds)w=(inside==(a==6))?1./(3*(inside?64:32)):0;
     else w=inside?0:.8184/.88*(i<24?.28/8:.60/24);
     if(!w)continue;
     double u=dot(h,b.phi)-b.r.y;
     ans+=w*u*u;
     for(int j=0;j<D;j++){
       dh[j]+=2*w*u*b.phi[j];b.df[j]+=2*w*u*h[j];
     }
   }
   if(a==3){
     ans+=.8184*rho*dot(h,h); // Envelope theorem with penalized outer objective.
   }else{
     begin=cpu();V adj=solve(M,dh);dt+=cpu()-begin;
     if(a==5){
       V gd(D);double mean=0;
       for(int j=0;j<D;j++)mean+=(gd[j]=-lam*adj[j]*h[j])*d[j]/D;
       for(int j=0;j<D;j++)g[D+group(j)]+=d[j]*(gd[j]-mean);
     }else for(int i=0;i<96;i++)if(i%6/2!=omit){
       auto &b=z[i];
       double t=dot(h,b.phi)-b.r.y,v=dot(adj,b.phi);
       for(int j=0;j<D;j++)b.df[j]-=b.r.weight*(t*adj[j]+v*h[j]);
     }
   }
   tm.record(dt,lam);
 }
 if(a!=5)for(auto &b:z)back(model,b.r.x,b.phi,b.df,g);
 return ans;
}
void update(Train&t,int a,const Episode&e,Setting opt,Timer&tm){
 double l=loss(a,t.m,e,opt.rho,t.g,tm);
 demand(isfinite(l),"invalid loss");t.steps++;
 double rate=opt.lr*sqrt(1-pow(.999,t.steps))/(1-pow(.9,t.steps));
 for(size_t i=0;i<t.g.size();i++){
   double g=t.g[i];demand(isfinite(g),"invalid gradient");
   t.v[i]=.9*t.v[i]+.1*g;
   t.s[i]=.999*t.s[i]+.001*g*g;
   t.m.w[i]=clamp(t.m.w[i]-rate*t.v[i]/(sqrt(t.s[i])+1e-8),-.65,.65);
   demand(isfinite(t.m.w[i]),"invalid step");
 }
}
void guard(double end){
 struct statvfs fs{};struct rusage u{};
 demand(!getrusage(RUSAGE_SELF,&u)&&u.ru_maxrss<512L*1024*1024,"memory");
 demand(!statvfs(".",&fs)&&fs.f_bavail*double(fs.f_frsize)>2480.*1048576,"disk");
 demand(getpriority(PRIO_PROCESS,0)==10&&cpu()<end,"time or priority");
}

