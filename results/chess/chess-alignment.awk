# LC_ALL=C awk -f chess-alignment.awk chess-alignment.tsv
BEGIN {
    FS="\t"
    split("mirror none scramble", layout, " ")
    split("26611 27378 28569", total, " ") # terminal MSE sums in millionths
}
function need(ok) { if (!ok) { print "Check failed at line", NR; bad=1; exit 1 } }
NR==1 { need(NF==18 && $1=="layout" && $17=="terminal_mse"); next }
{
    need(NF==18 && ($1=="mirror" || $1=="none" || $1=="scramble"))
    need($2~/^[012]$/ && !seen[$1,$2]++)
    need($3==32 && $4==($1=="none"?1:2)*$3 && $5==(768+1+2)*$3+1)
    need($6==1303389 && $7==67106 && $8==15 && $9==8192)
    need($10==int(($6+$9-1)/$9)*$8 && $11==$6*$8)
    need($12=="adamw" && $13==0.01 && $14==0 && $15=="mps" && $16~/^[1-9][0-9]*$/)
    need($17~/^0[.][0-9]+$/ && length($17)==8 && $18=="0.008786")
    y=substr($17,3)+0
    loss[$1,$2]=y; sum[$1]+=y; sq[$1]+=y*y; elapsed[$1]+=$16
}
END {
    if (bad) exit 1
    need(NR==10)
    print "layout mean_MSE sample_SD mean_rounded_elapsed_s"
    for (k=1;k<=3;k++) {
        t=layout[k]; need(sum[t]==total[k])
        printf "%s %.9f %.9f %.2f\n",t,sum[t]/3e6,sqrt((3*sq[t]-sum[t]^2)/6)/1e6,elapsed[t]/3
    }
    print "seed scramble-minus-mirror none-minus-mirror scramble-minus-none mirror-minus-hand (millionths)"
    for (s=0;s<3;s++) {
        m=loss["mirror",s]; n=loss["none",s]; r=loss["scramble",s]
        print s,r-m,n-m,r-n,m-8786
    }
    for (k=2;k<=3;k++) {
        t=layout[k]; delta=sum[t]-sum["mirror"]
        printf "mirror reduction vs %s %.9f (%.3f%%)\n",t,delta/3e6,100*delta/sum[t]
    }
}
