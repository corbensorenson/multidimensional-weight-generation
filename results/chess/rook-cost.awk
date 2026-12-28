# POSIX awk. W is reconstructed game work, F counts fills of four 64-value rows.
function need(x,why) { if(!x){ bad=1; print "Invalid Rook cost table: " why; exit 1 } }
function abs(x) { return x<0 ? -x : x }
function med(a,b,c, t) {
    if(a>b){ t=a;a=b;b=t }
    if(b>c)b=c
    return a>b ? a : b
}
function positive(x) {return x~/^[1-9][0-9]*$/}
BEGIN {
    FS="\t"
    split("R14-0 R14-1 R15-0-0 R15-0-1 R15-1-0 R15-1-1 R15-2-0 R15-2-1",ids," ")
    split("q0 q48 q80 sparse sumstored",method," ")
    split("14740 41004 57484 56980 98700",bytes," ")
    split("873461 931507 931511 931513",noise," ")
    fixed=24230
}
NR==1 {
    need($0=="game\tarena_seed\topp_depth\topp_noise\tcolour\ttarget_moves\tnodes\treader\tretained_B\trequests\tfills\tcharged_per_move\tdocking_per_move\tcpu1_us\tcpu2_us\tcpu3_us","header")
    next
}
{
    n=NR-2
    g=(n<10 ? int(n/5)+1 : int((n-10)/4)+3)
    r=(n<10 ? n%5+1 : (n-10)%4+2)
    h=int((g-1)/2)
    need(NF==16 && g<=8 && $1==ids[g] && $8==method[r],"record order")
    need($2==(h ? 712343+h : 712340) && $3==(h ? h+3 : 5) && $4==noise[h+1] && $5==(g%2 ? "White" : "Black"),"game")
    need(positive($6) && positive($7) && $9==bytes[r] && positive($12) && positive($13) && $12>$13,"count")
    if(g in moves) need(moves[g]==$6 && nodes[g]==$7,"denominator")
    moves[g]=$6; nodes[g]=$7
    if(r<=3) {
        need(positive($10) && positive($11) && $11<=$10,"fills")
        if(g in requests) need(requests[g]==$10,"requests")
        requests[g]=$10
        if(r==1) need($10==$11,"no cache")
        F[g,r]=$11
    } else need($10=="-" && $11=="-","stored table")
    W[g,r]=$6*$12
    if(g<=2) need($14=="-" && $15=="-" && $16=="-","unavailable CPU")
    else {
        need(positive($14) && positive($15) && positive($16),"native trials")
        cpu[r]+=med($14,$15,$16)
    }
}
END {
    if(bad)exit 1
    need(NR==35,"missing rows")
    print "game units/fill base_units predicted_Q48_units total_abs_pct gap_abs_pct parity_fills/move Q80_fills/move"
    for(g=1;g<=8;g++){
        k=(g<=2 ? 1 : 2)
        need(F[g,2]>F[g,3] && W[g,2]>W[g,3],"positive gap")
        if(k==1) need(F[g,1]>F[g,2] && W[g,1]>W[g,2],"endpoints")
        c=(k==1 ? (W[g,1]-W[g,3])/(F[g,1]-F[g,3]) : fixed)
        b=W[g,3]-c*F[g,3]
        pred=b+c*F[g,2]
        gap=W[g,2]-W[g,3]
        err=abs(pred-W[g,2])
        totalpct=100*err/W[g,2]; gappct=100*err/gap
        crossing=(W[g,5]-b)/c/moves[g]
        printf "%s %.6f %.3f %.3f %.6f %.6f %.4f %.4f\n",ids[g],c,b,pred,totalpct,gappct,crossing,F[g,3]/moves[g]
        if(k==1)need(totalpct<0.006,"two-game total error")
        if(gappct>maxgap[k])maxgap[k]=gappct
        if(totalpct>maxtotal[k])maxtotal[k]=totalpct
        M[k]+=moves[g]; R[k]+=requests[g]; N[k]+=nodes[g]
        for(r=1;r<=5;r++){U[k,r]+=W[g,r];T[k,r]+=F[g,r]}
    }
    need(M[1]==140 && R[1]==1843613 && T[1,2]==74492 && T[1,3]==7237,"early totals")
    need(M[2]==541 && N[2]==2787064 && R[2]==6362729 && T[2,2]==444706 && T[2,3]==78347,"later totals")
    for(k=1;k<=2;k++){
        c=(k==1 ? (U[k,1]-U[k,3])/(T[k,1]-T[k,3]) : fixed)
        parity=(T[k,3]+(U[k,5]-U[k,3])/c)/M[k]
        printf "Rook%d pooled: moves %d requests %d Q48/Q80 fills %d/%d slope %.6f parity %.4f observed %.4f max total/gap errors (%%) %.6f/%.6f\n",13+k,M[k],R[k],T[k,2],T[k,3],c,parity,T[k,3]/M[k],maxtotal[k],maxgap[k]
    }
    for(r=2;r<=5;r++)printf "%s six-game units %.0f CPU_us %d\n",method[r],U[2,r],cpu[r]
    diff=U[2,2]-U[2,3]; estimate=fixed*(T[2,2]-T[2,3])
    need(diff==8863786424 && estimate==8876878570 && maxgap[2]>.15 && 100*abs(estimate-diff)/diff<.15,"gap scope")
    printf "Six-game Q48 minus Q80: predicted %.0f observed %.0f gap error %.6f%% total error %.6f%%\n",estimate,diff,100*abs(estimate-diff)/diff,100*abs(estimate-diff)/U[2,2]
    need(U[2,3]==44808372650 && U[2,4]==61420846832 && U[2,5]==43361745229,"charged controls")
    need(cpu[2]==1324793 && cpu[3]==1174679 && cpu[4]==1504259 && cpu[5]==1046253,"sum of medians")
    for(r=4;r<=5;r++)printf "Q80 vs %s: work %+.5f%% CPU %+.5f%%\n",method[r],100*(U[2,3]/U[2,r]-1),100*(cpu[3]/cpu[r]-1)
}
