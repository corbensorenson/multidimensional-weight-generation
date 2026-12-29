# LC_ALL=C awk -f ordinary.awk starts.tsv ordinary.tsv
function need(v,msg){if(!v){bad=1; print "Invalid comparison: " msg; exit 1}}
function same(a,b){return ("@" a)==("@" b)}
function uint(x){return x~/^(0|[1-9][0-9]*)$/}
function loss(x){return length(x)<=64 && x~/^[0-9]+([.][0-9]+)?([eE][-+]?[0-9]+)?$/ && x+0<=1.7976931348623157e308}
function pct(h){return sprintf("%.2f",h/100)}
# Accumulate seconds and nanoseconds separately. Never add rounded displays.
function timepart(key,t,failed,    p,ns){
    if(t=="NA"){need(failed,key " missing time");return}
    need(t~/^(0|[1-9][0-9]*)([.][0-9]+)?$/,key " time")
    split(t,p,"[.]")
    need(length(p[1])<=9 && length(p[2])<=9 && t+0>0,key " seconds or precision")
    ns=substr(p[2] "000000000",1,9)+0
    secs[key]+=p[1]+0; frac[key]+=ns; coverage[key]++
}
function timing(k,   carry,total){
    carry=int(frac[k]/1e9)
    total=sprintf("%.0f.%09d",secs[k]+carry,frac[k]-carry*1e9)
    print k,(coverage[k]+0) "/10",(coverage[k]==10?total:"NA")
}
# 9*S^2 > (22621571628540993/10^16)^2 * Q, exact decimal comparison.
# Q <= 10^10. Each single-digit multiply plus carry fits exactly.
function direction(s,q,   a,b,t,i,c,digits) {
    if(!s)return "UNRESOLVED"
    if(q){
        a=sprintf("%.0f",9*s*s) "00000000000000000000000000000000"
        digits="511735502945210794183785881426049"
        for(i=length(digits);i>0;i--){
            t=substr(digits,i,1)*q+c
            b=(t%10) b; c=int(t/10)
        }
        if(c)b=sprintf("%.0f",c) b
        if(length(a)<length(b) || (length(a)==length(b) && ("@" a)<=("@" b)))return "UNRESOLVED"
    }
    return s>0?"D_HIGHER":"O_HIGHER"
}
BEGIN {
    FS=OFS="\t"
    head[1]="model\tstart\tseed\tupdates\ttrain_draws\tfinal_weights\thits\terrors\ttest_images\taccuracy_pct\tmean_nats\ttrain_process_cpu_s\ttrain_wall_s\tstatus"
    head[2]="slot\tseed\tstatus\thits\timages\tmean_nats\ttrain_process_cpu_s\ttrain_wall_s\tdirect_hits\tdirect_process_cpu_s"
}
FNR==1{file++;need(file<=2 && $0==head[file],"header or file order");next}
file==1 {
    i=++nr
    id=sprintf("%s%02d",i<=10?"D":"V",(i-1)%10+1)
    need(i<=20 && NF==14 && $2==id && $1==(i<=10?"direct511":"raw377"),"main position")
    need(uint($3) && $3>0 && $3<=4294967295 && !seen[$3]++,id " seed")
    if(i>10)next
    need(same($4,"25680") && same($5,"6574080") && $6=="EMA",id " recipe")
    seed[i]=$3; d[i]=$7; ds[i]=$14; shown[i]=$12; dw[i]=$13
    if($14=="Failed"){
        for(j=7;j<=11;j++)need($j=="-",id " failed score")
    }else{
        need(($14=="Scored"||$14=="Lowest") && uint($7) && $7<=10000 && same($9,"10000"),id " score")
        need(same($8,10000-$7) && same($10,pct($7)) && loss($11),id " metrics")
        if(!nd++ || $7<lo)lo=$7
    }
    next
}
file==2 {
    i=++no; id=sprintf("O%02d",i)
    need(nr==20 && i<=10 && NF==10 && $1==id && same($2,seed[i]),id " ordinal or seed")
    need(same($9,d[i]),id " direct hits")
    df=ds[i]=="Failed"; ofail=$3=="FAILED"
    if(!df)need(ds[i]==(d[i]==lo?"Lowest":"Scored"),id " direct minimum")
    if(ofail)need($4=="-" && $5=="-" && $6=="-",id " failed score")
    else need($3=="SCORED" && uint($4) && $4<=10000 && same($5,"10000") && loss($6),id " score")
    timepart("D_cpu_s",$10,df);timepart("D_wall_s",dw[i],df)
    timepart("O_cpu_s",$7,ofail);timepart("O_wall_s",$8,ofail)
    if($10=="NA")need(shown[i]=="NA",id " direct time coverage")
    else {
        need(shown[i]~/^(0|[1-9][0-9]*)[.][0-9][0-9]$/,id " direct display")
        # Compare decimal nanoseconds against the half-centisecond boundary.
        split($10,p,"[.]");split(shown[i],v,"[.]")
        gap=(p[1]-v[1])*1e9+substr(p[2] "000000000",1,9)-v[2]*1e7
        need(gap>=-5000000 && gap<=5000000,id " direct timing mismatch")
    }
    diff="-"
    if(!df && !ofail){
        x=d[i]-$4; diff=pct(x)
        sum+=x; squares+=x*x; w+=(x>0); l+=(x<0); pairs++
    }
    row[i]=sprintf("D%02d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s",i,id,$2,ds[i],d[i],df?"-":pct(d[i]),$3,$4,ofail?"-":pct($4),diff,$10,dw[i],$7,$8)
}
END {
    if(bad)exit 1
    need(file==2 && nr==20 && no==10,"expected 20 main and 10 ordinary rows")
    print "D","O","seed","D_status","D_hits","D_pct","O_status","O_hits","O_pct","D_minus_O_pp","D_cpu_s","D_wall_s","O_cpu_s","O_wall_s"
    for(i=1;i<=10;i++)print row[i]
    print "fit_time","coverage","sum_seconds"
    timing("D_cpu_s"); timing("D_wall_s"); timing("O_cpu_s"); timing("O_wall_s")
    if(pairs!=10)print "INCOMPLETE",(pairs+0) "/10","NO_PAIRED_ESTIMATE"
    else{
        q=10*squares-sum*sum; m=sum/1000; sd=sqrt(q/90)/100
        half=2.2621571628540993*sd/sqrt(10)
        print "pairs","D_wins","ties","O_wins","mean_pp","sample_sd_pp","lower95_pp","upper95_pp","direction"
        printf "10/10\t%d\t%d\t%d\t%.15g\t%.15g\t%.15g\t%.15g\t%s\n",w,10-w-l,l,m,sd,m-half,m+half,direction(sum,q)
    }
}
