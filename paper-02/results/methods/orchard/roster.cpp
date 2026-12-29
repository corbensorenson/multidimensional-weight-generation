#include "orchard.hpp"
int main(int ac,char**av){
 check(ac==5,"m s c starts");set<Map> all;int starts=stoi(av[4]);
 auto sign=[](Key key,int law){
 return makeRelation(Key{key.split,key.id,0}.rng(1),law);};
 auto record=[](int type,int i,Map m){cerr<<type<<" "<<i<<" ";for(auto x:m)cerr<<int(x);cerr<<"\n";};
 for(int l=0;l<2;l++)for(int i=0;i<36;i++)all.insert(sign({l,i,0},l));
 for(int l=0;l<2;l++)for(int i=0;i<48;i++)all.insert(sign({2,i,l},l));
 for(int s:{3,4})for(int i=0;i<32;i++)for(int law:{0,1})all.insert(sign({s,i,0},law));
 int idx=0;
 for(int type=0;type<10;type++){
 int n=stoi(av[type==0?1:type==1?2:3]);int g=0,run=0;
 for(int i=0;g<n;i++){
 auto s=sign({6+type,i,0},type>=8?type-8:type);
 if(!all.insert(s).second){record(-1-type,i,s);run=0;continue;}
 int block=type<2?32:12;
 if(run==0){cout<<(idx?"\n":""); ++idx; cout<<idx<<" "<<type<<" "<<starts<<" "<<i;}
 else cout<<" "<<i;
 run=(run+1)%block;g++;record(type,i,s);}
 }
 cout<<"\n";}
