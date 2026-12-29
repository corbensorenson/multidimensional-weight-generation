Map makeRelation(Random r,int law){
 for(;;){
 auto m=drawRelation(r,law);int belts=0,weather=0;
 for(int i=0;i<32;i++){belts+=m[i]!=m[i^4]||m[i]!=m[i^8];weather+=m[i]!=m[i^16];}
 if(belts&&weather)return m;}}
