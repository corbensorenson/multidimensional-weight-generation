#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>
typedef struct {double x[50]; int n;} Row;
typedef struct {int n;double m,s;int nonzero;} Estimate;
typedef struct {char label[40];Estimate e;} Pair;
static Pair pairs[10][100];static int sizes[10];
static void ck(int ok,int line){if(!ok){fprintf(stderr,"audit error %d\n",line);exit(1);}}
#define verify(x) ck(!!(x),__LINE__)
static void emit(int law,const char*tag,const char*test,double z){
 char key[40];snprintf(key,40,"%s_%s",tag,test);int j=0;
 while(j<sizes[law]&&strcmp(pairs[law][j].label,key))j++;
 if(j==sizes[law]){verify(j<100);strcpy(pairs[law][j].label,key);sizes[law]++;}
 Estimate*e=&pairs[law][j].e;double a=z-e->m;
 e->n++;e->m+=a/e->n;e->s+=a*(z-e->m);if(z)e->nonzero=1;}
static int valid(Row *r,int n,int type,char*name){
 double*x=r->x;int target=(type<2?4:28)*8;
 if(name[0]=='V')return n==18;
 if(name[0]=='T'&&name[2]=='I')return n==10;
 if(n!=(name[0]=='T'?29:50))return 0;
 int count=name[0]=='T'?(name[1]=='X'?32:8):target;
 for(int i=0;i<7;i++)if(x[i]<0||x[i]>(1<<i)*count||floor(x[i])!=x[i]||(i&&x[i]<x[i-1]))return 0;
 if(n==29){
 for(int i=11;i<=23;i+=4)if(x[i]<0||x[i]>x[i+1]||x[i+1]<count*(32-(i==11?1:i==15?4:i==19?8:16)))return 0;
 return x[28]==count;}
 if(x[14]!=target||x[15]!=(type<2?4096:16384)||x[16]+x[18]!=x[15])return 0;
 if(x[20]-x[22]+x[23]!=x[21]||x[22]>x[24]||x[24]>x[20])return 0;
 int cap=!strcmp(name+1,"W")||!strcmp(name+1,"large")?65536:!strcmp(name+1,"small")?4096:16384;
 return x[36]<=8*cap&&x[36]>0;}
static const char* keys[]={"PG","PF","PN","PH","PD","PY","PR","PK","PW","PL","Psmall","BG","CG","CF","CN","TXG","TXF","TXH","TXD","TXR","TXY","TXU","TXN","TXJ"};
#define NK (sizeof keys/sizeof keys[0])
static void inspect(int t,Row*r){
 for(int i=0;i<(int)NK;i++){double*x=r[i].x;const char*k=keys[i];
 if(t>=2&&k[0]=='C'){verify(!r[i].n);continue;}
 verify(r[i].n>0);
 if(i<15){
 int j=i>=12?12:i==11?11:0;
 for(int h=4;h<=6;h+=2)emit(t,k,h==4?"early":"full",(r[j].x[h]-x[h])*100./((t<2?4:28)*8*(1<<h)));
 if(i<11)emit(t,k,"ret",(r[0].x[13]-x[13])*100./((t<2?7:31)*8*64));
 if(i==0||i==9||i==10||i==11){verify(x[20]>0);
 emit(t,k,"gross",x[22]*100./x[20]);emit(t,k,"lost",(x[20]-x[21])*100./((t<2?7:31)*8*32));}
 }else{
 double*y=r[15].x;verify(x[0]==y[0]);
 emit(t,k,"early",(y[4]-x[4])*100./512);
 for(int h=11;h<=23;h+=4){
 verify(x[h+1]==y[h+1]);emit(t,k,h==11?"u1":h==15?"u4":h==19?"u8":"u16",(y[h]-x[h])*100./x[h+1]);}
 }}
 if(t<2){verify(r[0].x[36]==8*5405&&r[8].x[36]==8*13597);verify(2*r[0].x[36]<r[8].x[36]);
 for(int j=0;j<14;j++)verify(r[0].x[j]==r[2].x[j]);}
 for(int j=0;j<29;j++)verify(r[15].x[j]==r[22].x[j]);}
int main(void){
 FILE*f=fopen("ROSTER","r");verify(f);char head[2048],buf[4096];int blocks=0,total=0,last[10]={0};long records=0;
 while(fgets(head,sizeof head,f)){
 int batch=atoi(strtok(head," ")),t=atoi(strtok(NULL," ")),n=atoi(strtok(NULL," "));verify(t>=0&&t<10&&n==8&&batch==++blocks);
 int ids[40],m=0;char*q;
 while((q=strtok(NULL," \n"))){verify(m<40);ids[m++]=atoi(q);}
 snprintf(buf,sizeof buf,"jobs/q%d/rows.gz",batch);gzFile z=gzopen(buf,"rb");verify(z);
 for(int i=0;i<m;i++){
 int id=ids[i];verify(id+1>last[t]);last[t]=id+1;total++;
 Row tab[NK];memset(tab,0,sizeof tab);
 for(int l=0;l<(t<2?113:99);l++){
 verify(gzgets(z,buf,sizeof buf)&&strchr(buf,'\n'));records++;
 verify(atoi(strtok(buf," "))==t);verify(atoi(strtok(NULL," "))==id);
 char*k=strtok(NULL," ");verify(k&&strlen(k)<16);verify(atoi(strtok(NULL," "))==n);
 Row r={0};while((q=strtok(NULL," \n"))){char*end;double v=strtod(q,&end);verify(isfinite(v)&&!*end&&r.n<50);r.x[r.n++]=v;}
 verify(valid(&r,r.n,t,k)&&!valid(&r,r.n-1,t,k));
 if(k[0]=='P'){double v=r.x[4];r.x[4]=1e8;verify(!valid(&r,r.n,t,k));r.x[4]=v;v=r.x[22];r.x[22]=-1;verify(!valid(&r,r.n,t,k));r.x[22]=v;}
 for(size_t h=0;h<NK;h++)if(!strcmp(k,keys[h])){verify(!tab[h].n);tab[h]=r;}
 }
 inspect(t,tab);}
 verify(!gzgets(z,buf,sizeof buf)&&gzeof(z)&&gzclose(z)==Z_OK);}
 fclose(f);verify(blocks==369&&total==8192);
 for(int t=0;t<10;t++)for(int j=0;j<sizes[t];j++){Estimate e=pairs[t][j].e;
 verify(e.n==(t<2?3072:256));double adj=e.nonzero?4*sqrt(e.s/(e.n-1)/e.n):-100*expm1(log(.05/128)/e.n);
 printf("%d %s %d %.13g %.13g %.13g\n",t,pairs[t][j].label,e.n,e.m,e.m-adj,e.m+adj);}
 fprintf(stderr,"%d blocks %d curricula %ld records\n",blocks,total,records);}
