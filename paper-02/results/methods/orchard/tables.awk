BEGIN{
print "panel arm n games1 2 4 8 16 32 64 return1 2 4 8 16 32 64 firstCue repeated" > "curves.txt"
print "panel arm n original final gross repair ever rare worst fresh unidentified immediate later swapped-old-new new-old old-old new-new" > "retention.txt"
print "panel arm n player_us miss serialized allocated load_us revisions ties evicted p50 p95 p99 mean_max" > "costs.txt"
print "panel arm n t1 t2 t4 t8 t16 t32 t64 u1 u4 u8 u16 nll1 nll4 nll8 nll16 first16_new rest_new moved" > "forks.txt"
print "panel arm n change0 changeLast changed signs related unrelated shared earlierDelta earlierAction actionFrequency" > "influence.txt"
print "panel arm n old1 t1 t16 t64 afterA afterOpposite old2 t1 t16 t64 afterA afterOpposite chance64 chance16" > "switch.txt"
}
$1=="A"{
p=$2" "$3" "$4
if($3~/^T/){if($3~/I$/)file="influence.txt";else file="forks.txt";
printf "%s",p >file;for(i=5;i<=NF;i++)printf " %.5f",$i >file;print "" >file;next}
if($3~/^V/){printf "%s",p >"switch.txt";for(i=5;i<=NF;i++)printf " %.5f",$i >"switch.txt";print "" >"switch.txt";next}
printf "%s",p >"curves.txt";for(i=5;i<=18;i++)printf " %s",($3~/^C/&&i>=12?"NA":sprintf("%.3f",$i)) >"curves.txt";printf " %.3f %.3f\n",$39,$40 > "curves.txt"
printf "%s",p >"costs.txt";for(i=27;i<=38;i++)printf " %.4f",$i >"costs.txt";print "" >"costs.txt"
if($3!~/^C/){
printf "%s",p >"retention.txt";for(i=19;i<=26;i++)printf " %.4f",$i >"retention.txt";for(i=41;i<=47;i++)printf " %s",($3!~/^P[LG]$/&&i>=44?"NA":sprintf("%.4f",$i)) >"retention.txt";print "" >"retention.txt"}
}
