#include "core/data.hpp"
#include <iostream>
#include <sys/stat.h>
#include <set>
#include <memory>
#include <cfenv>
using namespace std;
struct Slot {
 int i, seed, code, h, mode;
 string id,root;
 Slot(int ix,int s,int a):i(ix),seed(s),code(a),h(a==1?20032:8192),mode(a<2?3:0){
   id=string(1,"NLPZA"[a])+(i<10?"0":"")+to_string(i);root="runs/"+id+"/";
 }
 void select()const{policy=code==2?1:code==3?2:0;}
};
vector<Slot> roster(){
 vector<Slot> v; ifstream f("seeds.tsv");int i,r,pos; set<int> all;
 for(int b=1;b<=10;b++){need(bool(f>>i>>r>>pos)&&i==b&&r>0&&all.insert(r).second,"roster");
   for(int a=0;a<5;a++)v.emplace_back(i,r,a);
 }need((f>>ws).eof(),"extra");return v;
}
void claim(const string& path){need(!mkdir(path.c_str(),0700),"claim exists");}
string digest(const vector<float>& v){return ::hash(v.data(),v.size()*4);}
void fit(const Slot& s){
 claim("runs/"+s.id); s.select();
 Data data;data.roster.resize(55000);iota(data.roster.begin(),data.roster.end(),0);
 need(::hash(data.roster.data(),220000)=="c1561109ae92f7228ef27ad57e95801c4169409ba3685e8478c2e9405368e982","ids");
 auto seq=data.stream(s.seed,s.h);need(seq.size()==size_t(s.h)*64,"trajectory");
 double c=now(),wall=now(CLOCK_MONOTONIC);
 Fit f(s.mode,s.seed); string initial=digest(f.q);
 auto e=make_unique<Engine<float>>(f.s,64);
 vector<float> x(64*784);int y[64];
 for(int j=0;j<s.h;j++){
  data.batch(x.data(),y,seq.data()+64*j,64,false);
  double loss=step(f,*e,x.data(),y,s.h);
  need(isfinite(loss)&&f.step==j+1,"step");
  if(!((j+1)%1024)||j+1==s.h){space();cout<<s.id<<" "<<j+1<<" "<<now()-c<<endl;}
 }
 double cpu=now()-c,elapsed=now(CLOCK_MONOTONIC)-wall;
 string final=pack(f,s.h,false);need(final.size()==1536,"master");
 writefile(s.root+"final.bin",final);need(readall(s.root+"final.bin")==final,"export");
 ostringstream rec;rec<<setprecision(12)<<s.id<<'\t'<<s.seed<<'\t'<<f.step<<'\t'<<policy<<'\t'<<initial<<'\t'
 <<::hash(seq.data(),8192*64*4)<<'\t'<<::hash(seq.data(),seq.size()*4)<<'\t'<<sha(final)<<'\t'<<cpu<<'\t'<<elapsed<<'\n';
 writefile(s.root+"receipt",rec.str());
}
vector<Fit> audit(const vector<Slot>& v){
 vector<Fit> out; set<string> unique;
 string prefix, ordinary,wide;
 for(const auto& s:v){
  s.select(); string path=s.root;need(readall(path+"exit")=="0\n","job failed");
  string id,init,head,stream,pin;int seed,h,k;double c,w;
  istringstream f(readall(path+"receipt"));
  need(bool(f>>id>>seed>>h>>k>>init>>head>>stream>>pin>>c>>w)&&(f>>ws).eof(),"receipt");
  need(id==s.id&&seed==s.seed&&h==s.h&&k==policy&&c>0&&w>0,"identity");
  if(!s.code){prefix=head;ordinary=init;}
  if(s.code==2)wide=init;
  need(prefix==head&&(s.code==1||stream==head)&&init==(s.mode?ordinary:wide),"paired");
  string bytes=readall(path+"final.bin");
  need(sha(bytes)==pin&&unique.insert(pin).second,"identity");
  out.emplace_back(s.mode,s.seed);Fit& m=out.back();need(init==digest(m.q),"init");
  loadfit(m,h,h,false,bytes);need(bytes==pack(m,h,false),"roundtrip");
 }
 need(out.size()==50,"missing");return out;
}
Bytes qfile(bool images){
 string path=getenv("Q_ROOT");path+=images?"qmnist-test-images-idx3-ubyte.gz":"qmnist-test-labels-idx2-int.gz";
 string src=readall(path);need(sha(src)==(images?"43fc22bf7498b8fc98de98369d72f752d0deabc280a43a7bcc364ab19e57b375":"9fbcbe594c3766fdf4f0b15c5165dc0d1e57ac604e01422608bb72c906030d06"),"Q pin");
 Bytes b(images?16+60000*784:12+60000*32);
 z_stream z{};z.next_in=(Bytef*)src.data();z.avail_in=src.size();z.next_out=b.data();z.avail_out=b.size();
 need(inflateInit2(&z,31)==Z_OK&&inflate(&z,Z_FINISH)==Z_STREAM_END&&z.total_in==src.size()&&z.total_out==b.size()&&inflateEnd(&z)==Z_OK,"gzip");
 auto be=[&](int i){uint32_t u;memcpy(&u,b.data()+i,4);return __builtin_bswap32(u);};
 need(be(4)==60000,"rows");
 if(images){need(be(0)==0x803&&be(8)==28&&be(12)==28,"q images");return Bytes(b.begin()+16+10000*784,b.end());}
 need(be(0)==0xc02&&be(8)==8,"labels");Bytes y;
 for(int j=10000;j<60000;j++){auto t=be(12+j*32);need(t<10,"Q class");y.push_back(t);}return y;
}
void score(const vector<Slot>& v,const vector<Fit>& fits){
 claim("grading");
 Bytes px=qfile(true),labels=qfile(false); Data d;
 vector<float> x(64*784);int y[64];
 for(size_t j=0;j<v.size();j++){
  const auto& s=v[j];s.select(); const auto& f=fits[j];
  auto e=make_unique<Engine<float>>(f.s,64);e->load(f.q);
  string pred;ostringstream out;
  out<<setprecision(14)<<s.id<<'\t'<<s.seed;
  for(bool val:{false,true}){
   int n=val?5000:50000,correct=0;double loss=0;
   for(int b=0;b<n;b+=64){
    int m=min(64,n-b);
    for(int i=0;i<m;i++){
     const auto* row=val?d.at(55000+b+i):px.data()+(b+i)*784;
     for(int k=0;k<784;k++)x[i*784+k]=float(row[k])/255.f;
     y[i]=val?d.label[8+55000+b+i]:labels[b+i];
    }
    loss+=e->batch(f.q,x.data(),y,m,false)*m;
    for(int i=0;i<m;i++){int k=e->pred[i];correct+=k==y[i];pred+=char(k+16*(k==y[i]));}
   }
   need(isfinite(loss)&&pred.size()==(val?55000:50000),"score");out<<'\t'<<correct<<'\t'<<loss/n;
  }
  writefile("grading/"+s.id+".choices",pred);out<<'\t'<<sha(pred)<<'\n';writefile("grading/"+s.id+".row",out.str());cout<<s.id<<" complete"<<endl;
 }
}
int main(int argc,char**argv){
 try{
  setup();need(fegetround()==FE_TONEAREST&&argc>=2,"setup");auto v=roster();string op=argv[1];
  if(op=="fit"&&argc==3){for(const auto&s:v)if(s.id==argv[2]){fit(s);return 0;}}
  if(op=="audit"&&argc==2){audit(v);cout<<"50 terminals checked\n";return 0;}
  if(op=="score"&&argc==2&&getenv("Q_ROOT")){auto a=audit(v);score(v,a);return 0;}
  if(op=="pre"&&argc==2){
   for(auto& s:v){s.select();Fit f(s.mode,s.seed);need(f.q.size()==377,"fit");auto e=make_unique<Engine<float>>(f.s,64); e->load(f.q);}
   cout<<"50 initial states, no training or data\n";return 0;
  }
  throw runtime_error("arguments");
 }catch(const exception&e){cerr<<"halt "<<e.what()<<endl;return 2;}
}
