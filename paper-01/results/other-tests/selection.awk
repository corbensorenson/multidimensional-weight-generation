# LC_ALL=C awk -f selection.awk selection.tsv
function check(ok) { if (!ok) { print "Mismatch at line", NR; bad=1; exit 1 } }
function absval(x) { return x < 0 ? -x : x }
BEGIN {
    FS="\t"
    split("digits clothing digits clothing panel_1 panel_2 panel_3 panel_4 panel_5", group, " ")
    split("0.12516 0.09206 0.06848 0.02042", gain, " ")
    split("5 5 4 3 7 11 3 8 3", wins, " ")
}
NR==1 {
    check($0=="group\tcontrol\tloss_unit\ttargets\tpair_unit\tpairs\tselected_loss\tcontrol_loss\tgain\tloss_wins")
    next
}
{
    i=NR-1
    check(i<=9 && NF==10 && $1==group[i] && $10~/^[0-9]+$/ && $10==wins[i])
    check($4~/^[0-9]+$/ && $6~/^[0-9]+$/ && $7~/^[0-9]+[.][0-9]+$/ && $8~/^[0-9]+[.][0-9]+$/ && $9~/^-?[0-9]+[.][0-9]+$/)
    check(absval($8-$7-$9) <= (i<=4 ? 0.0001050001 : 1e-12))
    if (i<=4) {
        check($2==(i<=2 ? "moved_refit" : "residual_variance") && $3=="bits_per_image")
        check($4==6000 && $5=="start" && $6==5 && $9==gain[i])
        if (i<=2) { base[$1]=$7; moved+=$10 } else check(base[$1]==$7)
        if ($9<0.02 || $10<4) missed++
    } else {
        check($2=="shuffled_refit" && $3=="bits_per_byte" && $5=="stream" && $6==16)
        check($4==(i==5 ? 98304 : 49152))
        targets+=$4; pairs+=$6; a+=$7; b+=$8; g+=$9; w+=$10; losses+=($9<0)
    }
}
END {
    if (bad) exit 1
    check(NR==10 && moved==10 && missed==1 && targets==294912 && pairs==80 && w==32 && losses==4)
    check(absval(a/5-1.948321210)<5e-10 && absval(b/5-1.946331103)<5e-10 && absval(g/5+0.001990107)<5e-10)
    print "Images: 10/10 vs moved. Clothing vs variance: 3/5, below 4/5."
    printf "Text: %.9f vs %.9f bits/byte, gain %+.9f, %d/%d streams.\n", a/5,b/5,g/5,w,pairs
}
