/* C11. Read cache.tsv on stdin. Times are seconds. Compare only within shape.
   Each triple counts A faster / tied / slower. No pairing by measurement index. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) {fprintf(stderr,"Check failed at line %d\n",__LINE__);return 1;} } while (0)

typedef struct { double t[6], omit[6], med; int bytes; } Row;
typedef struct { int count[4][3]; } Stats;
static const char *name[]={"full","blocks","direct"};

static double median(const double *t, int skip) {
    double x[6]; int n=0;
    for(int i=0;i<6;i++) if(i!=skip) {
        int j=n++;
        while(j && x[j-1]>t[i]) {x[j]=x[j-1];j--;}
        x[j]=t[i];
    }
    return n==5 ? x[2] : (x[2]+x[3])/2;
}

static void add(Stats *s,int k,double a,double b) {
    ++s->count[k][1+(a>b)-(a<b)];
}
static void show(const Stats *s) {
    for(int k=0;k<4;k++){
        const int *p=s->count[k];
        printf("\t%d/%d/%d",p[0],p[1],p[2]);
    }
}
/* --storage prices a frozen full reader after construction. No rate is
   assigned to it. The percentage uses the two original timed policies. */
int main(int argc, char **argv) {
    int storage=argc==2 && !strcmp(argv[1],"--storage");
    CHECK(argc==1 || storage);
    char header[512],policy[16]; int width,streams,params,train,buf,cache,state;
    Stats totals[2][3][3]={0};
    CHECK(fgets(header,sizeof header,stdin) && strstr(header,"pass1_s") && strstr(header,"pass6_s"));
    if(storage) puts("width\tstreams\tfactors_B\tdense_projection_B\tblocks_projection_B\tfull_original_B\tfull_recalculated_B\tblocks_B\tdirect_B\tprojection_ratio\ttensor_ratio\tmeasured_blocks_pct_full_speed");
    else puts("width\tstreams\tA\tB\tmedian\tdrop_one\tdrop_each\traw\tB_minus_A_ms\tsaved_B_from_A\tpct_of_A");
    for(int d=64;d<=256;d*=2) for(int z=0;z<2;z++) {
        int m=z?8:1,common=0; Row r[3];
        for(int k=0;k<3;k++) {
            Row *p=&r[k]; double med,rate;
            CHECK(scanf("%d%d%15s%d%d%d%d%d%d",&width,&streams,policy,&params,&train,&buf,&cache,&state,&p->bytes)==9);
            CHECK(width==d && streams==m && !strcmp(policy,name[k]));
            CHECK(params>0 && params<2000000 && train==4*params && buf==384 && state==4*(385*d+16));
            CHECK(cache==(k==0?72*d*d:k==1?24576:0));
            if(k==0) common=train+buf+m*state;
            CHECK(common==train+buf+m*state && p->bytes==common+cache);
            for(int i=0;i<6;i++) CHECK(scanf("%lf",p->t+i)==1 && p->t[i]>0 && isfinite(p->t[i]));
            CHECK(scanf("%lf%lf",&med,&rate)==2);
            p->med=median(p->t,-1);
            CHECK(fabs(p->med-med)<=5.001e-13 && fabs(96*m/p->med-rate)<=5.001e-7);
            for(int i=0;i<6;i++) p->omit[i]=median(p->t,i);
        }
        if(storage) {
            int outer=6*16*((3*d/8)*(d/8)+4*4+2*2);
            CHECK(params==outer+10*d*d+378*d+266);
            int dense=r[0].bytes-common, reduced=r[0].bytes-4*outer;
            int blocks=4*outer+r[1].bytes-common;
            printf("%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.6f\t%.6f\t%.6f\n",
                   d,m,4*outer,dense,blocks,r[0].bytes,reduced,r[1].bytes,r[2].bytes,
                   (double)dense/blocks,(double)reduced/r[1].bytes,100*r[0].med/r[1].med);
            continue;
        }
        for(int a=0;a<2;a++) for(int b=a+1;b<3;b++) {
            Stats s={0}; Row x=r[a], y=r[b];
            add(&s,0,x.med,y.med);
            for(int i=0;i<6;i++){
                add(&s,1,x.omit[i],y.med);
                add(&s,1,x.med,y.omit[i]);
                for(int j=0;j<6;j++) {
                    add(&s,2,x.omit[i],y.omit[j]);
                    add(&s,3,x.t[i],y.t[j]);
                }
            }
            for(int k=0;k<4;k++) for(int q=0;q<3;q++) totals[z][a][b].count[k][q]+=s.count[k][q];
            printf("%d\t%d\t%s\t%s",d,m,name[a],name[b]);show(&s);
            printf("\t%.6f\t%d\t%.6f\n",1000*(y.med-x.med),x.bytes-y.bytes,100.*(x.bytes-y.bytes)/x.bytes);
        }
    }
    CHECK(scanf(" %c",policy)==EOF && !ferror(stdin));
    if(storage) return 0;
    for(int z=0;z<2;z++) for(int a=0;a<2;a++) for(int b=a+1;b<3;b++) {
        printf("all\t%d\t%s\t%s",z?8:1,name[a],name[b]);show(&totals[z][a][b]);
        puts("\t-\t-\t-");
    }
    return 0;
}
