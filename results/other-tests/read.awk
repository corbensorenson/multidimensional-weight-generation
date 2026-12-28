# In this directory, run awk -f read.awk representations.tsv
BEGIN {
    FS="\t"
    screen="hypercube pair triple both subset ternary partition multiset permutation partial walk signed nearest cosine walsh9 four"
    reserved="mix shuffle_mix signed shuffle_signed hypercube walsh9 four stride512 sep756"
    split(screen " " reserved, names, " ")
}
function fail() { print "Invalid table at line " NR; bad=1; exit 1 }
function contrast(mode,a,b,    i,j) {
    i=mode SUBSEP a; j=mode SUBSEP b
    printf "%-9s %-14s %-15s %+9.4f %+9.4f  %+10.6f %+10.6f\n", mode,a,b,da[i]-da[j],ca[i]-ca[j],dl[j]-dl[i],cl[j]-cl[i]
}
NF!=16 { fail() }
NR==1 {
    if ($1!="mode" || $2!="rule" || $11!="digits_accuracy_pct" || $12!="digits_bits_per_image" ||
        $13!="clothing_accuracy_pct" || $14!="clothing_bits_per_image") fail()
    next
}
{
    s=(NR<=17)
    if ($1!=(s?"screen":"reserved") || $2!=names[NR-1] || $5!=(s?3:4) ||
        $6!=(s?96:192) || $7!=64 || $8!=(s?2048:3072)) fail()
    spatial=(NR<=13 || $2=="signed" || $2=="shuffle_signed" || $2=="hypercube")
    if (spatial ? ($3!~/^[1-9][0-9]*$/ || $4!~/^[1-9][0-9]*$/ || $4>64 || $4>$3) : ($3!="NA" || $4!="NA")) fail()
    if (s ? $9!="NA" : $9!~/^[1-9][0-9]*$/) fail()
    for (i=10;i<=16;i++) if ($i!~/^[0-9]+([.][0-9]+)?$/ || $i<=0) fail()
    if ($11>100 || $13>100) fail()
    key=$1 SUBSEP $2
    da[key]=$11; dl[key]=$12; ca[key]=$13; cl[key]=$14
    if (!s) { bytes[$2]=$10; dc[$2]=$15; cc[$2]=$16 }
}
END {
    if (bad) exit 1
    if (NR!=26) fail()
    print "Positive favors A. Each pair shows digits then clothing."
    print "mode      A              B                  accuracy (pp)          bits saved"
    contrast("screen","signed","permutation")
    contrast("screen","signed","hypercube")
    split("hypercube sep756 walsh9 four shuffle_signed",refs," ")
    for (k=1;k<=5;k++) contrast("reserved","signed",refs[k])
    contrast("reserved","mix","signed")
    contrast("reserved","mix","shuffle_mix")
    printf "Reserved signed vs sep756: %.2f%% fewer packet bytes, %.3fx / %.3fx CPU per fit\n",100*(1-bytes["signed"]/bytes["sep756"]),dc["signed"]/dc["sep756"],cc["signed"]/cc["sep756"]
}
