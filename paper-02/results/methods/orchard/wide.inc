 void ensemble(Slot&v){
 Random rng{stream};stream=rng.next();
 fill(v.kernel.begin(),v.kernel.end(),0);
 for(int it=0;it<12;it++){
 Evidence t;
 if(it%3==0)t=e;else for(int j=0;j<e.size;j++)t.add(e.past[rng.pick(e.size)]);
 auto m=discover(affinities(t,it%3),geometry,{rng.next()});
 for(int i=0;i<32;i++)for(int j=0;j<32;j++)if(i!=j)v.kernel[32*i+j]+=m[i]==m[j]?3:-1;
 }}
