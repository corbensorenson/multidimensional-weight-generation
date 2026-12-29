BEGIN{FS=OFS="\t"; arms="NLPZA"}
NR==1{next}
{
 a=substr($1,1,1); n[a]++; loop[a]+=$4; process[a]+=$5; wall[a]+=$6
}
END{
 if(NR!=51)exit 1
 print "arm","fits","loop_cpu_s","process_cpu_s","elapsed_sum_s","cpu_vs_long"
 for(i=1;i<=5;i++){
    a=substr(arms,i,1)
    if(n[a]!=10)exit 1
    printf "%s\t%d\t%.6f\t%.2f\t%.2f\t%.6f\n",a,n[a],loop[a],process[a],wall[a],process[a]/process["L"]
 }
}
