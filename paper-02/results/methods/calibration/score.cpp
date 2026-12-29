#include "io.hpp"
#include <Accelerate/Accelerate.h>
V project(const Model&m,const Rows&q,const V&truth,int &rank){
 int n=256,d=D,one=1,lwork=65536,info=-1;
 vector<double>X(n*d),left(n*d),workspace(lwork),s(d),p(n);
 for(int i=0;i<n;i++){
   V v=features(m,q[32+i].x);
   for(int j=0;j<d;j++)X[n*j+i]=v[j];
 }
 char some='S',none='N';double dummy=0;
 dgesvd_(&some,&none,&n,&d,X.data(),&n,s.data(),left.data(),&n,&dummy,&one,workspace.data(),&lwork,&info);
 demand(!info&&s[0]>0,"SVD");
 rank=0;
 for(int j=0;j<d;j++)if(s[j]>1e-12*s[0]){
   double c=0;rank++;
   for(int i=0;i<n;i++)c+=left[j*n+i]*truth[i];
   for(int i=0;i<n;i++)p[i]+=left[j*n+i]*c;
 }
 return p;
}
int main(int argc,char**argv){
 demand(argc==2,"family");int f=stoi(argv[1]);guard(60);
 string dir="set"+to_string(f);
 demand(!filesystem::exists(dir+"/scores"),"already scored");
 ifstream in(dir+"/pred",ios::binary);ofstream out(dir+"/scores");
 out<<setprecision(17);
 array<array<double,12>,9> dev{};set<array<int,4>>unique;
 Packet p;int n=0;
 while(in.read((char*)&p,sizeof p)){
   int a=p.a,k=p.k,u=p.u;n++;
   demand(p.f==f&&u>=1&&u<=(f==2?16:256)&&a>=1&&a<=8&&k>=0&&k<12&&p.ep>=0&&p.ep<=1&&unique.insert({u,a,k,p.ep}).second,"row");
   Stream w(f,u);auto q=queries(w,f,u);auto x=points(w,f,u);
   double err[3]{};
   for(int i=0;i<320;i++){
     demand(q[i].x.a==x[i].a&&q[i].x.b==x[i].b,"query angle");
     int h=i<32?0:i<288?1:2;
     err[h]+=sq(p.pred[i]-q[i].y)/(h==1?128:16);
   }
   demand(err[1]>0&&isfinite(err[1]),"MSE");
   out<<f<<' '<<u<<' '<<a<<' '<<k<<' '<<p.ep<<' '<<err[1]<<' '<<err[0]<<' '<<err[2];
   if(f==2){if(!p.ep)dev[a][k]+=err[1]/16;}
   else{
     V truth;
     for(int j=32;j<288;j++)truth.push_back(w.device.truth(q[j].x));
     int rank;V proj=project(basis(mapping(p),a),q,truth,rank);
     double span=0,fit=0,clean=0,noise=0,cross=0;
     for(int i=0;i<256;i++){
       double r=p.pred[32+i]-truth[i],v=truth[i]-q[32+i].y;
       clean+=sq(r)/128;span+=sq(proj[i]-truth[i])/128;fit+=sq(p.pred[32+i]-proj[i])/128;
       noise+=v*v/128;cross+=r*v/64;
     }
     demand(abs(span+fit-clean)<1e-10&&abs(clean+noise+cross-err[1])<1e-10,"decompose");
     out<<' '<<span<<' '<<fit<<' '<<clean<<' '<<noise<<' '<<cross<<' '<<rank;
   }
   out<<'\n';
 }
 demand(n==countRows(f)&&in.eof()&&!in.gcount()&&out.good(),"coverage");
 if(f==2){
   demand(!filesystem::exists("choice"),"choice exists");
   ofstream settings("choice");cout<<setprecision(14);
   for(int a=2;a<=6;a++){
     int best=0;double cost=1e99;
     for(int k=0;k<12;k++){
       double e=a==6?.5*(dev[6][k]+dev[7][k]):dev[a][k];
       Setting o=option(a,k),b=option(a,best);
       cout<<a<<" "<<k<<" "<<o.lr<<" "<<o.rho<<" "<<dev[a][k]<<" "<<dev[7][k]<<" "<<e<<"\n";
       if(tie(e,o.lr,o.rho)<tie(cost,b.lr,b.rho)){best=k;cost=e;}
     }
     settings<<a<<" "<<best<<"\n";if(a==6)settings<<7<<" "<<best<<"\n";
   }
   demand(settings.good(),"save");
 }
 cout<<"scored "<<f<<" "<<n<<endl;guard(60);
}

