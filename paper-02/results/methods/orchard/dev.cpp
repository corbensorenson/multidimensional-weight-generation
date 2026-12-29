#include "play.hpp"
int main(){
 check(CLOCKS_PER_SEC==1000000,"clock");
 for(int i=0;i<36;i++)for(int law:{0,1}){
 Key key{law,i,0};Course w(key,law,8);
 for(char c:string("FGAYKCWNE"))for(int t=0;t<(c=='E'?1:3);t++){
 auto at=clock();auto z=play(w,{c,t},c=='F'||c=='Y'?t:0,key.rng(25).next(),0,false,false);
 cout<<law<<" "<<i<<" "<<c<<" "<<t<<" "<<z.curve[4]<<" "<<z.curve[6]<<" "<<z.spent<<" "<<clock()-at<<"\n";}}
}
