# Compare each receipt-backed row. Timings and floating losses are descriptive.
function require(ok) { if (!ok) {bad=1; exit 1} }
BEGIN { FS=OFS="\t" }
NR==FNR {
    require(NF==10)
    for (i=1;i<=10;i++) ref[FNR,i]=$i
    n=FNR
    next
}
FNR==1 {
    require(n==51 && NF==10)
    for (i=1;i<=10;i++) require(ref[1,i]==$i)
    print "id","seed","steps","q_change_hits","val_change_hits","cpu_change_s"
    next
}
{
    require(NF==10 && FNR<=51)
    for (i=1;i<=3;i++) require(ref[FNR,i]==$i)
    q=$7-ref[FNR,7]; v=$9-ref[FNR,9]
    different+=(q!=0 || v!=0)
    print $1,$2,$3,q,v,sprintf("%.2f",$5-ref[FNR,5])
}
END {
    if (bad || FNR!=51 || NR!=102) exit 1
    if (different) exit 2
}
