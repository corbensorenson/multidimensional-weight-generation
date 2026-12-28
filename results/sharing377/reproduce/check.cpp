// Independent check of saved identities, order, time sources and hit encodings. No model or pixel access.
#include <CommonCrypto/CommonDigest.h>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <set>
#include <numeric>
#include <cassert>
#include <cstring>
#include <cmath>
#include <cstdint>
using namespace std;
string readstr(string path){ifstream in(path,ios::binary); assert(in); return {istreambuf_iterator<char>(in),{}};}
string digest(const void *p,int n){unsigned char b[32];CC_SHA256(p,n,b);ostringstream x;x<<hex<<setfill('0');for(int v:b)x<<setw(2)<<v;return x.str();}
string digest(const string& buf){return digest(buf.data(),buf.size());}
vector<uint32_t> sequence(uint32_t seed){
 vector<uint32_t> ids,order(55000);
 for(unsigned epoch=1;epoch<=24;epoch++){
  iota(order.begin(),order.end(),0u);
  uint32_t state=seed^1423996u^(epoch*2654435769u);
  for(int left=55000;left>=2;left--){
   state=state^(state<<13);state=state^(state>>17);state=state^(state<<5);
   swap(order[left-1],order[state%left]);
  }
  ids.insert(ids.end(),order.begin(),order.begin()+859*64);
 }
 return ids;
}
int main(int argc,char**argv){
 assert(argc==2);bool scored=string(argv[1])=="scored";assert(scored||string(argv[1])=="fits");
 ifstream roots("seeds.tsv");set<string> pins;
 cout<<setprecision(17);
 cout<<"id\tseed\tsteps\tinitial_sha256\tprefix_sha256\tstream_sha256\tfinal_sha256\tloop_cpu_s\tprocess_cpu_s\twall_s";
 if(scored)cout<<"\tq_hits\tq_nats\tval_hits\tval_nats";
 cout<<'\n';
 for(int i=1;i<=10;i++){
  int row,seed,idx;assert(roots>>row>>seed>>idx);assert(row==i);
  auto ids=sequence(seed);string wide,ordinary;
  for(char a:string("NLPZA")){
   bool narrow=a=='N'||a=='L';int steps=a=='L'?20032:8192;
   string name=string(1,a)+(i==10?"":"0")+to_string(i),base="runs/"+name;
   assert(readstr(base+"/exit")=="0\n");
   string key,init,prefix,stream,packet;int seed2,h,k;double cpu,wall;
   istringstream rec(readstr(base+"/receipt"));
   assert(rec>>key>>seed2>>h>>k>>init>>prefix>>stream>>packet>>cpu>>wall);
   assert(key==name&&seed==seed2&&steps==h&&k==(a=='P'?1:a=='Z'?2:0));
   assert(prefix==digest(ids.data(),8192*64*4)&&stream==digest(ids.data(),h*64*4));
   if(a=='N')ordinary=init;
   if(a=='P')wide=init;
   assert(init==(narrow?ordinary:wide)&&wide!=ordinary);
   auto bytes=readstr(base+"/final.bin");assert(bytes.size()==1536&&pins.insert(packet).second&&packet==digest(bytes));
   uint32_t m[]={0x4d313501u,narrow?3u:0u,uint32_t(seed),uint32_t(h),uint32_t(h),377,0};
   assert(!memcmp(m,bytes.data(),28));
   istringstream tm(readstr(base+".cost"));string tag,line;double real,user,sys;
   for(int j=0;j<2;j++)assert(getline(tm,line)&&line.rfind("identity ",0)==0);
   assert(tm>>tag>>real&&tag=="real");assert(tm>>tag>>user&&tag=="user");assert(tm>>tag>>sys&&tag=="sys");
   assert(cpu>0&&wall>0&&real+.02>=wall&&cpu<=user+sys+.03);
   cout<<name<<'\t'<<seed<<'\t'<<h<<'\t'<<init<<'\t'<<prefix<<'\t'<<stream<<'\t'<<packet<<'\t'<<fixed<<setprecision(6)<<cpu<<'\t'<<setprecision(2)<<user+sys<<'\t'<<real;
   if(scored){
    string where="grading/"+name;
    istringstream score(readstr(where+".row"));int q,v;string qloss,vloss,sha;
    assert(score>>key>>seed2>>q>>qloss>>v>>vloss>>sha);
    string report=readstr(where+".choices");assert(key==name&&seed2==seed&&report.size()==55000&&digest(report)==sha);
    int total[2]={};
    for(int j=0;j<55000;j++){unsigned b=(unsigned char)report[j];assert(b<26&&(b%16)<10);total[j>=50000]+=b/16;}
    assert(q==total[0]&&v==total[1]);
    cout<<'\t'<<q<<'\t'<<qloss<<'\t'<<v<<'\t'<<vloss;
   }
   cout<<'\n';
  }
 }
 assert(pins.size()==50);
}
