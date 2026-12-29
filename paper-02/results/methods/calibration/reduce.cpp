// Paired effects. The statistical unit is one source bank and its target instrument.
#include <iostream>
#include <iomanip>
#include <fstream>
#include <cmath>
#include <vector>
#include <map>
#include <array>
#include <cassert>
#include <algorithm>
using namespace std;
using Row=array<double,9>;
struct Sum{
 int n=0,better=0;
 double mean=0,M=0;
 void add(double x){
   assert(isfinite(x));double d=x-mean;mean+=d/++n;M+=d*(x-mean);better+=x>0;
 }
};
int main(){
 cout<<setprecision(14);int qualify=0,drop=0;
 for(int f:{3,4}){
   string path="set"+to_string(f)+"/";
   ifstream file(path+"scores");
   map<array<int,3>,Row> t;
   int family,u,a,k,ep;
   while(file>>family>>u>>a>>k>>ep){
     Row v;for(auto &x:v)assert(file>>x);
     assert(family==f&&v[0]>0&&t.emplace(array<int,3>{u,a,ep},v).second);
   }
   assert(t.size()==4096);
   for(int e:{0,1}){
     map<string,Sum> contrasts;
     for(int b=1;b<=8;b++){
       Row sum{};int minrank=35;
       for(int i=1;i<=256;i++){
         auto z=t.at({i,b,e});for(int j=0;j<9;j++)sum[j]+=z[j];minrank=min(minrank,int(z[8]));
       }
       cout<<"level "<<f<<" "<<e<<" "<<b;for(int j=0;j<8;j++)cout<<" "<<sum[j]/256;
       cout<<" "<<minrank<<"\n";
     }
     for(int i=1;i<=256;i++){
       auto h=t.at({i,4,e});
       for(int b:{1,2,3,5,8})contrasts["4v"+to_string(b)].add(100*(1-h[0]/t.at({i,b,e})[0]));
       contrasts["7v6"].add(100*(1-t.at({i,7,e})[0]/t.at({i,6,e})[0]));
       for(int j:{1,2,3,4,5,7})
         contrasts[vector<string>{"","old","near","span","within","clean","","cross"}[j]].add(t.at({i,3,e})[j]-h[j]);
     }
     for(auto &[name,w]:contrasts){
       assert(w.n==256);double sd=sqrt(w.M/255),d=2.254715518617074*sd/16;
       cout<<"contrast "<<f<<" "<<e<<" "<<name<<" "<<w.n<<" "<<w.mean<<" "<<w.mean-d<<" "<<w.mean+d<<" "<<sd<<" "<<w.better<<"\n";
       if(!e&&name=="4v3"){qualify+=w.mean-d>5;drop+=w.mean+d<=5;}
     }
   }
 }
 cout<<"decision "<<(qualify==2?"PASS":drop==2?"DROP":"UNCLEAR")<<"\n";
}
