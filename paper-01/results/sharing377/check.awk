# Read the five consecutive records of each seed in N,L,P,Z,A order.
# POSIX awk. Rebuild the summaries from integer hit counts.
function need(ok,msg) {
    if (!ok) { bad=1; print "Invalid aggregate: " msg; exit 1 }
}
function abs(x) { return x<0 ? -x : x }
# Integral from 0 to x of u^(a-1) (1-u)^(b-1) by the binomial series.
# x is at most 1/2. The common beta normalizer is B(9/2,1/2).
function beta(x,a,b,    j,c,v) {
    c=1; v=1/a
    for (j=1; j<=80; ++j) {
        c*=x*(j-b)/j
        v+=c/(a+j)
    }
    return x^a*v/norm
}
function tail(t,    y) {
    y=t*t
    if (y<=9) return 1-beta(y/(9+y),.5,4.5)
    return beta(9/(9+y),4.5,.5)
}
# Equivalent to Holm step-down. For each hypothesis take the largest
# Bonferroni p over the nonempty subsets that contain that hypothesis.
function adjusted(k,    subset,j,count,smallest,out) {
    out=0
    for (subset=1; subset<16; ++subset) {
        if (int(subset/(2^(k-1)))%2==0) continue
        count=0; smallest=1
        for (j=1; j<=4; ++j) if (int(subset/(2^(j-1)))%2) {
            ++count
            if (pv[j]<smallest) smallest=pv[j]
        }
        if (count*smallest>out) out=count*smallest
    }
    return out>1 ? 1 : out
}
function summary(s,    i,j,k,a,b,d,total,s2,n,z,mult,p) {
    n=(s==1 ? 50000 : 5000)
    mult=100/n
    print (s==1 ? "QMNIST" : "validation")
    for (j=1; j<=5; j++) {
        a=substr(arms,j,1); total=0
        for (i=1;i<=10;i++) total+=hits[s,i,a]
        printf "%s %d %.6f %.2f\n",a,total,total*mult/10,cpu[a]
    }
    for (k=1;k<=8;k++) {
        a=substr(pair[k],1,1); b=substr(pair[k],3,1)
        total=s2=w[k]=tie[k]=0
        for (i=1; i<=10; ++i) {
            d=hits[s,i,a]-hits[s,i,b]
            total+=d; s2+=d*d
            w[k]+=(d>0); tie[k]+=(d==0)
        }
        mean[k]=total*mult/10
        sd[k]=mult*sqrt((10*s2-total*total)/90)
        if (s==1 && k<=4) pv[k]=(sd[k]==0 ? (total==0) : tail(mean[k]*sqrt(10)/sd[k]))
    }
    print "pair mean_pp wins ties sd lower upper p Holm supported"
    for (k=1;k<=8;k++) {
        z=crit*sd[k]/sqrt(10)
        printf "%s %.12g %d %d %.12g %.12g %.12g",pair[k],mean[k],w[k],tie[k],sd[k],mean[k]-z,mean[k]+z
        if (s==1 && k<=4) {
            p=adjusted(k)
            printf " %.12g %.12g %s\n",pv[k],p,(p<.05 && mean[k]>0 ? "YES" : "NO")
        } else print " - - descriptive"
    }
    if (mean[5]>0) printf "retained P Z %.12g %.12g\n",mean[1]/mean[5],mean[2]/mean[5]
    else print "retained P Z undefined undefined"
}
BEGIN {
    FS="\t"
    arms="NLPZA"
    split("P-N Z-N A-P A-Z A-N P-L Z-L A-L",pair," ")
    norm=35*atan2(0,-1)/128
    crit=2.2621571628540993
    need(abs(tail(crit)-.05)<1e-9 && tail(0)==1 && abs(tail(3)-.0149563639104)<1e-10,"t calibration")
}
NR==1 {
    need($0=="id\tseed\tsteps\tloop_cpu_s\tprocess_cpu_s\twall_s\tq_hits\tq_nats\tval_hits\tval_nats","header")
    next
}
{
    block=int((NR-2)/5)+1
    arm=substr(arms,(NR-2)%5+1,1)
    need(NF==10 && block<=10 && $1==sprintf("%s%02d",arm,block),"row order")
    need($2~/^[1-9][0-9]*$/ && $2<=2147483647 && $3==(arm=="L" ? "20032" : "8192") && $3~/^[1-9][0-9]*$/,"seed or steps")
    if (arm=="N") { seed=$2; need(!used[seed]++,"duplicate seed") }
    need($2==seed,"mismatched seed")
    for (i=4;i<=10;i++) need($i~/^[0-9]+([.][0-9]+)?$/ && $i>=0,"measurement")
    need($4>0 && $5>0 && $6>0 && $4<=$5+.03,"timing")
    need($7~/^[0-9]+$/ && $7<=50000 && $9~/^[0-9]+$/ && $9<=5000,"hit counts")
    hits[1,block,arm]=$7; hits[2,block,arm]=$9
    cpu[arm]+=$5
}
END {
    if (bad) exit 1
    need(NR==51,"expected all 50 runs")
    summary(1); summary(2)
}
