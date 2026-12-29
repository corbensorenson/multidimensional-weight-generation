// Independent saved-forecast check. No gradient, compact Gram, trainer, scorer or SVD.
#include "io.hpp"
using LD=long double;
using Vec=vector<LD>;
LD prod(const Vec&x,const Vec&y){return inner_product(x.begin(),x.end(),y.begin(),LD(0));}
double maxscore=0,maxfit=0,maxproj=0;
void closeTo(double x,double y,double &high,double tol){
 double gap=abs(x-y);high=max(gap,high);
 demand(isfinite(gap)&&gap<tol,"disagreement "+to_string(x)+" "+to_string(y));
}
Vec phi(const Packet&p,X x){
 double a=x.a,b=x.b;
 if(p.a==8){
   a=atan2(sin(x.a)+.2,cos(x.a)-.25)+.2*sin(x.b);
   b=atan2(sin(x.b)-.18,cos(x.b)+.2)-.18*sin(x.a);
 }else if(p.a!=1&&p.a!=5){
   double v[]={sin(x.a),cos(x.a),sin(x.b),cos(x.b),sin(x.a+x.b),cos(x.a-x.b)};
   for(int i=0;i<6;i++){a+=p.map[i]*v[i];b+=p.map[6+i]*v[i];}
 }
 Vec z{1};
 for(int i=0;i<=3;i++)for(int j=i?-2:1;j<=2;j++){
   z.push_back(cos(i*a+j*b));z.push_back(sin(i*a+j*b));
 }
 return z;
}
void verifyfit(const Packet&p,const Stream&w){
 // Dense QR via incremental Givens rotations of weighted rows.
 double diag0[35]{};int j=0;
 for(int a=0;a<=3;a++)for(int b=a?-2:0;b<=2;b++){
   double d=p.a==5?exp(p.map[a*3+abs(b)]):1.;
   diag0[j++]=d;if(a||b)diag0[j++]=d;
 }
 double norm=accumulate(diag0,diag0+35,0.)/35;
 double A[35][36]{};
 for(int h=0;h<35;h++)A[h][h]=sqrt(.055*diag0[h]/norm);
 Rows rows=w.old;for(auto&r:w.batches)append(rows,r);
 for(auto r:rows){
   auto z=phi(p,r.x);z.push_back(r.y);
   for(auto&v:z)v*=sqrt(r.weight);
   for(int i=0;i<35;i++){
     double l=sqrt(sq(A[i][i])+sq(z[i])),c=A[i][i]/l,s=z[i]/l;
     for(int h=i;h<36;h++){
       double old=A[i][h];A[i][h]=c*old+s*z[h];z[h]=c*z[h]-s*old;
     }
   }
 }
 Vec sol(35);
 for(int i=34;i>=0;i--){
   double v=A[i][35];for(int h=i+1;h<35;h++)v-=sol[h]*A[i][h];
   sol[i]=v/A[i][i];closeTo(sol[i],p.head[i],maxfit,1e-8);
 }
}
Vec verifyrow(const Packet&p){
 Stream w(p.f,p.u);verifyfit(p,w);
 Vec s(8),y,v,obs;vector<Vec> columns(35,Vec(256));
 Vec h(p.head,p.head+35);
 for(int i=0;i<40;i++){
   auto rows=w.device.patch(i<36?w.patches[i]:w.near[i-36],key(p.f,p.u,10,i),8,.19);
   for(auto r:rows){
     auto z=phi(p,r.x);
     double estimate=prod(z,h);
     int g=i<4?1:i<36?0:2;
     closeTo(estimate,p.pred[obs.size()],maxfit,1e-10);obs.push_back(r.y);
     s[g]+=sq(estimate-r.y)/(g?16:128);
     if(!g&&p.f>2){
       for(int j=0;j<35;j++)columns[j][y.size()]=z[j];
       y.push_back(w.device.truth(r.x));v.push_back(estimate);
     }
   }
 }
 if(p.f>2){
   Vec proj(256);
   for(int j=0;j<35;j++){
     auto &c=columns[j];
     for(int pass:{1,2}){(void)pass;
       for(int i=0;i<j;i++){
         auto &b=columns[i];double wgt=prod(c,b);
         for(int l=0;l<256;l++)c[l]-=wgt*b[l];
       }
     }
     double n=sqrt(prod(c,c));demand(n>1e-12,"rank ambiguity");
     for(auto&x:c)x/=n;double coef=prod(c,y);
     for(int l=0;l<256;l++)proj[l]+=coef*c[l];
   }
   for(int j=0;j<256;j++){
     s[3]+=sq(y[j]-proj[j])/128;s[4]+=sq(v[j]-proj[j])/128;
     s[5]+=sq(v[j]-y[j])/128;s[6]+=sq(obs[j+32]-y[j])/128;
   }
   s[7]=s[0]-s[5]-s[6];
 }
 return s;
}
struct Cost{
 int n=0,maxsteps=0,minsteps=10000000,bytes=0;
 double seconds=0,gen=0,solve=0,target=0,steps=0,hi=0,lam=0;
 void note(const Packet&p){
   n++;maxsteps=max(maxsteps,p.steps);minsteps=min(minsteps,p.steps);steps+=p.steps;
   bytes=p.bytes;seconds+=p.seconds;gen+=p.generation;solve+=p.solveCPU;
   target+=p.target;hi=max(hi,p.seconds);lam+=p.mean;
 }
};
using Key=array<int,3>;
int main(int argc,char**argv){
 demand(argc==2,"mode");bool dev=string(argv[1])=="dev";guard(78);
 cout<<setprecision(14);auto sel=settings();map<Key,Vec> stats;map<Key,Cost> expense;
 for(int f=dev?2:3;f<=(dev?2:4);f++){
   string path="set"+to_string(f)+"/";ifstream raw(path+"pred",ios::binary),tab(path+"scores");
   for(int u=1;u<=(dev?16:256);u++){
     double E[9][2][8]{};
     for(int t=0;t<8;t++){
       int a=(u+t-1)%8+1;bool learned=a>=2&&a<=7;
       for(int k=0;k<(dev&&learned?12:1);k++)for(int e:{0,1}){
         Packet p;int r,s,b,setting,endpoint;
         demand(bool(raw.read((char*)&p,sizeof p))&&bool(tab>>r>>s>>b>>setting>>endpoint),"missing data");
         demand(p.f==r&&p.u==s&&p.a==b&&p.k==setting&&p.ep==endpoint&&r==f&&s==u&&a==b&&e==endpoint&&setting==(dev?k:sel[a]),"order");
         demand(p.bytes==(learned?1912:1816),"restart");
         if(learned){
           demand(p.steps>0&&p.steps%4==0&&(e?p.seconds>=.0675:p.steps==360),"clock");
           demand(p.solves==p.steps*(a==2?0:a>=6?3:1)&&p.generation>0&&p.seconds>=p.solveCPU+p.generation,"cost");
         }
         expense[{f,a,e}].note(p);
         auto z=verifyrow(p);
         for(int j=0;j<(dev?3:8);j++){
           double d;demand(bool(tab>>d),"metric");closeTo(z[j],d,j<3?maxscore:maxproj,j<3?1e-10:1e-8);
           E[a][e][j]=z[j];
         }
         if(dev){if(!e)stats[{a,k,0}].push_back(z[0]);}
         else{int rank;demand(bool(tab>>rank)&&rank==35,"svd rank");}
       }
     }
     if(!dev)for(int e:{0,1}){
       for(int b:{1,2,3,5,8})stats[{f,e,b}].push_back((E[b][e][0]-E[4][e][0])*100/E[b][e][0]);
       stats[{f,e,6}].push_back((E[6][e][0]-E[7][e][0])*100/E[6][e][0]);
       for(int j:{1,2,3,4,5,7})stats[{f,e,10+j}].push_back(E[3][e][j]-E[4][e][j]);
     }
   }
   string extra;demand(raw.peek()==EOF&&!(tab>>extra),"trailing");
 }
 for(auto &[key,c]:expense){
   cout<<"price";for(int a:key)cout<<" "<<a;
   cout<<" "<<c.n<<" "<<c.steps/c.n<<" "<<c.minsteps<<" "<<c.maxsteps<<" "<<c.seconds/c.n<<" "<<c.hi<<" "<<c.gen/c.n<<" "<<c.solve/c.n<<" "<<c.lam/c.n<<" "<<c.target/c.n<<" "<<c.bytes<<"\n";
 }
 if(dev){
   for(int a=2;a<=6;a++){
     vector<tuple<double,double,double,int>> z;
     for(int k=0;k<12;k++){
       auto total=[&](int h){auto &v=stats.at({h,k,0});return accumulate(v.begin(),v.end(),0.)/16;};
       auto o=option(a,k);z.emplace_back(a==6?.5*(total(6)+total(7)):total(a),o.lr,o.rho,k);
     }
     sort(z.begin(),z.end());demand(get<3>(z.front())==sel[a],"selection");
   }
 }else{
   ifstream in("summary");string line;int n=0;
   while(getline(in,line)){
     if(line.rfind("contrast ",0))continue;
     istringstream x(line);string label,name;int f,e,m,count;double mean,lo,hi,sd;
     demand(bool(x>>label>>f>>e>>name>>m>>mean>>lo>>hi>>sd>>count),"summary");
     int b=map<string,int>{{"4v1",1},{"4v2",2},{"4v3",3},{"4v5",5},{"7v6",6},{"4v8",8},{"old",11},{"near",12},{"span",13},{"within",14},{"clean",15},{"cross",17}}.at(name);
     auto &v=stats.at({f,e,b});
     demand(m==256&&v.size()==256,"units");
     double mu=accumulate(v.begin(),v.end(),0.)/256,s=0;
     for(auto z:v)s+=sq(z-mu);
     double err=sqrt(s/255)*.1409197199135671;
     for(auto t:{make_pair(mu,mean),make_pair(mu-err,lo),make_pair(mu+err,hi)})closeTo(t.first,t.second,maxscore,1e-8);
     n++;
   }
   demand(n==48,"all contrasts");
 }
 guard(78);cout<<"checked "<<(dev?2368:8192)<<" max fit, projection and metric differences "<<maxfit<<" "<<maxproj<<" "<<maxscore<<endl;
}
