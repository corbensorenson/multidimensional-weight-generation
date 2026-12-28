# LC_ALL=C awk -f qmnist.awk starts.tsv qmnist.tsv qmnist-summary.tsv
function need(ok,msg) {
    if (!ok) {bad=1; print "Invalid table: " msg; exit 1}
}
function same(a,b) {return ("@" a)==("@" b)}
function within(errors,limit) {return errors<=limit}
function family(ok,n,r) {return (n==r && ok==r)?"PASS":"MISS"}
BEGIN {
    FS=OFS="\t"
    header[1]="model\tstart\tseed\tupdates\ttrain_draws\tfinal_weights\thits\terrors\ttest_images\taccuracy_pct\tmean_nats\ttrain_process_cpu_s\ttrain_wall_s\tstatus"
    header[2]="family\tslot\tseed\tweights\tcorrect\terrors\timages\taccuracy_pct\tmax_errors\tdecision"
    header[3]="family\ttrained\tcomplete\trequired\timages_per_start\tmax_errors\twithin_cap\tmean_pct\tlowest_slot\tlowest_pct\tworst_errors\tdecision"
    split("578 499 D V",label," "); split("578 499 511 377",trained," ")
    split("3 3 10 10",required," "); split("FULL D4 EMA MASTER",role," ")
    split("500 1000 500 1000",cap," ")
    # Public per-position counts prevent balanced edits or exchanges between seeds.
    split("489 584 566 749 730 746 586 550 546 659 588 580 557 559 527 634 789 890 810 852 795 878 924 865 879 932",err," ")
    need(within(500,500)&&within(1000,1000)&&!within(501,500)&&!within(1001,1000),"inclusive caps")
    need(family(3,3,3)=="PASS"&&family(9,10,10)=="MISS","all starts")
}
FNR==1 {
    ++file
    need(file<=3 && $0==header[file],"headers or file order")
    next
}
file==1 {
    i=++mainrows
    id=sprintf("%s%02d",i<=10?"D":"V",1+(i-1)%10)
    need(i<=20 && NF==14 && $1==(i<=10?"direct511":"raw377") && $2==id && $6==role[i<=10?3:4],id " reference")
    need($3~/^[1-9][0-9]*$/ && $3<=4294967295 && !seen[$3]++,id " reference seed")
    seed[id]=$3
    next
}
file==2 {
    i=++rows
    k=(i<=3?1:i<=6?2:i<=16?3:4)
    j=++n[k]
    id=(k<=2?label[k] "-" (j-1):sprintf("%s%02d",label[k],j))
    need(mainrows==20 && j<=required[k] && NF==10 && same($1,label[k]) && $2==id,id " order")
    need(same($3,k<=2?j-1:seed[id]) && $4==role[k],id " seed or weights")
    need(same($7,"50000") && same($6,err[i]) && same($5,50000-err[i]),id " counts")
    need(same($8,sprintf("%.3f",$5/500)) && same($9,cap[k]),id " accuracy or cap")
    pass=within($6+0,cap[k]+0)
    need($10==(pass?"PASS":"MISS"),id " decision")
    hits[k]+=$5; under[k]+=pass
    if(j==1 || $5<least[k]){least[k]=$5;worst[k]=id}
    next
}
file==3 {
    k=++groups
    need(rows==26 && k<=4 && n[k]==required[k],"incomplete roster")
    mean=sprintf("%.6f",hits[k]/(500*n[k]))
    low=sprintf("%.3f",least[k]/500)
    result=family(under[k],n[k],required[k])
    line=label[k] OFS trained[k] OFS n[k] OFS required[k] OFS "50000" OFS cap[k] OFS (under[k]+0)
    line=line OFS mean OFS worst[k] OFS low OFS (50000-least[k]) OFS result
    need($0==line,label[k] " summary")
    report[k]=sprintf("%s %d/%d %s%% mean %s%% minimum %d worst errors %s",label[k],under[k],n[k],mean,low,50000-least[k],result)
}
END {
    if(bad)exit 1
    need(file==3 && groups==4 && NR==53,"missing records")
    for(k=1;k<=4;k++)print report[k]
}
