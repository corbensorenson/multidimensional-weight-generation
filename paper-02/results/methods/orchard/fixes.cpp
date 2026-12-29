#include "play.hpp"
int main(){
 for(int i=0;i<48;i++)for(int q=0;q<2;q++){
 Key key{2,i,q};Course w(key,q,8);
 for(int t=0;t<3;t++){
 auto z=play(w,{'Y',t},0,key.rng(25).next(),0,false,false);
 cout<<q<<" "<<i<<" Y "<<t<<" "<<z.curve[4]<<" "<<z.curve[6]<<" "<<z.spent<<"\n";}
 auto base=play(w,{'G',2},0,key.rng(25).next(),0,false,false);
 cerr<<base.spent<<"\n";
 }}
