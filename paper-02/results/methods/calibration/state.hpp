#include "learn.hpp"
struct State{
 Model m;char rule;double lam;int count=0;
 V head,hist,target;Rows raw;
 bool moments()const{return rule=='m';}
 bool usesRows()const{return rule=='r'||rule=='b'||rule=='l'||rule=='i';}
 State(Model parent,char kind,double penalty):m(parent),rule(kind),lam(penalty),head(m.w.begin(),m.w.begin()+m.n()){
  if(kind=='m'||kind=='t'){hist.resize(moments()?117:m.n()*(m.n()+1)/2);target.resize(m.n());}
 }
 bool update(const Rows&data,bool anchor=false){
  if(data.empty()||(rule=='0'&&!anchor))return true;
  for(auto&r:data)if(!isfinite(r.y)||!isfinite(r.x.a)||!isfinite(r.x.b)||!(r.weight>0&&isfinite(r.weight)))return false;
  if(rule=='g'&&!anchor){
   V d(head.size());
   for(auto&r:data){auto z=features(m,r.x);double err=dot(z,head)-r.y;for(int i=0;i<m.n();i++)d[i]+=z[i]*err;}
   for(int i=0;i<m.n();i++)head[i]-=(lam>.1?.045:.015)*d[i]/data.size();
   count+=data.size();return true;
  }
  int n=m.n();Rows rows;
  if(usesRows()){
   rows=raw;int seen=count;
   for(auto&r:data){
    ++seen;
    if(rule=='b'&&rows.size()==38){int x=mix(105000000ULL+seen)%seen;if(x<38)rows[x]=r;}
    else rows.push_back(r);
   }
   if(rule=='l'||rule=='i'){raw=std::move(rows);count+=data.size();return true;}
  }
  bool store=rule=='m'||rule=='t';
  V a=store?hist:V(n*(n+1)/2),b=store?target:V(n);
  for(auto r:usesRows()?rows:data){X y;auto z=features(m,r.x,&y);add(a,b,z,r,moments(),y);}
  auto g=gram(a,n,moments());V t=b;
  for(int i=0;i<n;i++){g[i*n+i]+=lam;t[i]+=lam*m.w[i];}
  if(!factor(g,n))return false;
  V answer=solve(g,t);for(double x:answer)if(!isfinite(x))return false;
  head=std::move(answer);
  if(store){hist=std::move(a);target=std::move(b);}
  if(usesRows())raw=std::move(rows);
  count+=data.size();return true;
 }
 double predict(X x)const{
  if(rule=='l'||rule=='i'){
   double best=1e99,total=0,num=0,y=0;
   for(auto&r:raw){
    double d=sq(remainder(r.x.a-x.a,2*pi))+sq(remainder(r.x.b-x.b,2*pi));
    if(d<best){best=d;y=r.y;}
    double w=r.weight/sq((lam>.1?.035:.005)+d);
    total+=w;num+=r.y*w;
   }
   return rule=='l'?y:num/total;
  }
  return dot(head,features(m,x));
 }
 vector<char> pack()const{
  vector<char> out;auto emit=[&](const void*v,int n){auto c=(const char*)v;if(n)out.insert(out.end(),c,c+n);};
  int header[]={105,m.id,rule,count,int(raw.size()),m.n()};
  emit(header,24);emit(&lam,8);emit(&pi,8);
  if(rule!='l'&&rule!='i')for(auto v:{&m.w,&head,&hist,&target})emit(v->data(),v->size()*8);
  emit(raw.data(),raw.size()*sizeof(Row));return out;
 }
 static State reload(const vector<char>&buf){
  int h[6];int k=0;auto take=[&](void*p,int n){assert(k+n<=int(buf.size()));if(n)memcpy(p,buf.data()+k,n);k+=n;};
  take(h,24);double l,z;take(&l,8);take(&z,8);assert(z==pi&&h[0]==105&&h[4]>=0&&h[4]<=2048);
  State s(Model(h[1]),h[2],l);s.count=h[3];s.raw.resize(h[4]);assert(s.m.n()==h[5]);
  if(s.rule!='l'&&s.rule!='i')for(auto v:{&s.m.w,&s.head,&s.hist,&s.target})take(v->data(),v->size()*8);
  take(s.raw.data(),s.raw.size()*sizeof(Row));assert(k==int(buf.size()));return s;
 }
};
int lessons(int f){return f==5?64:32;}
int support(int f){return f==6?1:f==7?16:4;}
struct Stream{
 Machine device;Rows old;vector<Rows> batches;vector<X> patches,near;
 Stream(int f,int u):device(key(f,u,1),f==4){
  int n=lessons(f);RNG r{key(f,u,2)},rng{key(f,u,3)};
  vector<int> ord(n);iota(ord.begin(),ord.end(),1);
  for(int k=n;k>1;k--)swap(ord[k-1],ord[rng.idx(k)]);
  for(int i=0;i<4;i++){
   X x{pi*r.r(),pi*r.r()};patches.push_back(x);
   append(old,device.patch(x,key(f,u,4,i),4));
  }
  for(int i=0;i<n;i++){
   RNG a{key(f,u,5,ord[i])};
   X x{pi*a.r(),pi*a.r()};if(f==4)x.b=pi*copysign(sq(x.b/pi),x.b);
   if(f==5){
    if(i==8)x=patches[5];if(i==14)x={pi-.003,-pi+.005};
    if(i==21)x={patches[4].a,patches[7].b};
    if(i==32)x=patches[11];
   }
   patches.push_back(x);Rows d=device.patch(x,key(f,u,6,ord[i]),support(f),f==5&&i==32?1e-10:.21);
   if(f==5&&i==33)d=batches[32];
   batches.push_back(d);
  }
  for(int k=0;k<4;k++){
   auto x=patches[k+4];x.a+=.52;x.b-=.28;near.push_back(x);
  }
 }
};
