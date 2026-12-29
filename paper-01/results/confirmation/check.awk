# LC_ALL=C awk -f check.awk starts.tsv decisions.tsv
function need(ok,msg) {
    if (!ok) { failed=1; print "FAIL " msg; exit 1 }
}
function same(x,y) {return ("@" x)==("@" y)}
function yes(x) {return x?"yes":"no"}
function reaches(g,x) {return x >= (g=="D"?9900:9830)}
function qualifies(g,h,n,low,above) {
    return g=="D" ? (h>=99100 && n>=9 && above) : low>=9830
}
# Strict lower endpoint. Q = sum of squared pairwise hit differences.
# Compare 9*(hits-99000)^2 * 10^32 to (22621571628540993)^2 * Q.
# Multiply one decimal digit at a time. Q <= 2,500,000,000.
function strict(h,q,    a,b,k,i,t,carry) {
    if (h<=99000) return 0
    if (!q) return 1
    a=sprintf("%.0f",9*(h-99000)^2) "00000000000000000000000000000000"
    k="511735502945210794183785881426049"
    for (i=length(k);i>0;i--) {
        t=substr(k,i,1)*q+carry
        b=(t%10) b
        carry=int(t/10)
    }
    if (carry) b=sprintf("%.0f",carry) b
    if (length(a)!=length(b)) return length(a)>length(b)
    return ("@" a) > ("@" b)
}
BEGIN {
    FS="\t"
    startHeader="model\tstart\tseed\tupdates\ttrain_draws\tfinal_weights\thits\terrors\ttest_images\taccuracy_pct\tmean_nats\ttrain_process_cpu_s\ttrain_wall_s\tstatus"
    decHeader="model\tstarts\thits\tdecisions\tmin_hits\tat_floor_or_above\tmean_pct\tsample_sd_pp\tlower95_pct\tupper95_pct\tsum_train_process_cpu_s\tsum_train_wall_s\trule\tverdict"
    model["D"]="direct511"; model["V"]="raw377"
    rule["D"]="hits>=99100 & count(hits>=9900)>=9 & lower95_pct>99.00"
    rule["V"]="min_hits>=9830"
    need(!strict(99000,0) && strict(99001,0) && strict(99100,3600) && !strict(99100,90000),"strict endpoint")
    need(reaches("D",9900) && !reaches("D",9899) && reaches("V",9830) && !reaches("V",9829),"start floors")
    need(qualifies("D",99100,9,9892,1) && !qualifies("D",99099,9,9891,1) && !qualifies("D",99100,8,9898,1) && !qualifies("D",99100,9,9800,0),"D rule")
    need(qualifies("V",98300,10,9830,0) && !qualifies("V",98299,9,9829,1),"V rule")
    # Public seed and hit pairs in source order. Also catches balanced edits.
    split("2879481451/9897 1395859525/9918 2307127841/9912 3315051824/9891 2347850080/9918 2859885228/9889 3370857502/9902 2778082370/9915 424200633/9919 2346934650/9895",d," ")
    split("3388982163/9853 2910935237/9839 4029645971/9858 126095895/9857 54228759/9862 3733898506/9847 2776224344/9844 4104099893/9863 2678274413/9849 2534082335/9839",v," ")
}
FNR==1 {
    file++
    need(file<=2 && $0==(file==1?startHeader:decHeader),"headers or file order")
    next
}
file==1 {
    i=FNR-1; j=1+(i-1)%10; g=(i<=10?"D":"V")
    id=sprintf("%s%02d",g,j)
    need(i<=20 && NF==14 && $1==model[g] && $2==id && !seen[$3]++,id " identity")
    need(($3 "/" $7)==(g=="D"?d[j]:v[j]),id " seed or hits")
    need(same($4,g=="D"?"25680":"32768") && same($5,g=="D"?"6574080":"2097152") && $6==(g=="D"?"EMA":"MASTER"),id " training")
    need(same($8,10000-$7) && same($9,"10000") && same($10,sprintf("%.2f",$7/100)),id " counts")
    need($11~/^0[.][0-9]+$/ && $12~/^[0-9]+[.][0-9][0-9]$/ && $13~/^[0-9]+[.][0-9][0-9]$/ && $12>0 && $13>0,id " loss or time")
    for(k=1;k<j;k++) q[g]+=($7-hit[g,k])^2
    hit[g,j]=$7; status[g,j]=$14
    if(j==1 || $7<low[g])low[g]=$7
    total[g]+=$7; reached[g]+=reaches(g,$7); count[g]++
    cpu[g]+=int(100*$12+0.5); wall[g]+=int(100*$13+0.5)
    next
}
file==2 {
    g=(FNR==2?"D":"V"); groups++
    need(groups<=2 && NF==14 && $1==model[g] && count[g]==10,g " missing or extra start or summary")
    worst=""
    for(j=1;j<=10;j++){
        bottom=(hit[g,j]==low[g])
        need(status[g,j]==(bottom?"Lowest":"Scored"),g " status")
        if(bottom)worst=worst sprintf(" %s%02d",g,j)
    }
    h=total[g]; n=reached[g]; m=h/1000; sd=sqrt(q[g]/90)/100
    radius=2.2621571628540993*sd/sqrt(10)
    above=strict(h,q[g]); result=qualifies(g,h,n,low[g],above)?"PASS":"MISS"
    need(same($2,10) && same($3,h) && same($4,"100000") && same($5,low[g]) && same($6,n),g " summary counts")
    need(same($7,sprintf("%.3f",m)) && same($8,sprintf("%.12f",sd)),g " mean or SD")
    need(same($9,sprintf("%.12f",m-radius)) && same($10,sprintf("%.12f",m+radius)),g " interval")
    need(same($11,sprintf("%.2f",cpu[g]/100)) && same($12,sprintf("%.2f",wall[g]/100)),g " timing totals")
    need($13==rule[g] && $14==result,g " rule or verdict")
    report[g]=sprintf("%s completed 10/10, minimum %d/10000 (%.2f%%), lowest%s, at least %d: %d/10, hits %d/100000\n",g,low[g],low[g]/100,worst,g=="D"?9900:9830,n,h)
    report[g]=report[g] sprintf("  mean %.12f%%, sample SD %.12f pp, t(9) 95%% [%.12f%%, %.12f%%]\n  %s",m,sd,m-radius,m+radius,result)
    if(g=="D")report[g]=report[g] sprintf(" (mean >= 99.10%%: %s, nine or more: %s, lower > 99%%: %s)",yes(h>=99100),yes(n>=9),yes(above))
    else report[g]=report[g] " (interval descriptive only)"
}
END {
    if(failed)exit 1
    need(file==2 && groups==2 && NR==24,"incomplete tables")
    print report["D"]
    print report["V"]
}
