# POSIX awk. Supply unfinished.tsv then all-runs.tsv. Only validation scores.
# Default: support and size sensitivity. Other views: flow, arms, pairs,
# breakdown, chosen, effort. G = named group, U = ordinary, X = other mixer.
function need(ok,msg){if(!ok){err=1;print "Invalid input: " msg >"/dev/stderr";exit 1}}
function key(fields,  a,n,j,v){
    n=split(fields,a," ");v=""
    for(j=1;j<=n;j++)v=v "|" $(a[j])
    return v
}
function reason(   j){
    if($9=="timing")return "timing"
    if($9=="teacher")return "teacher"
    need($9=="search" && $15~/^[0-9]+[.][0-9]+$/,"stage or alpha")
    if($15+0>0)return "distillation"
    if($21!="final")return "no_final"
    if($24>1||linked[$1])return "ambiguous"
    if($24!=1)return "no_start"
    if($12=="none"||$13=="-")return "no_bank"
    for(j=1;j<=nf;j++)if($(fields[j])=="-"||$(fields[j])=="")return "missing_settings"
    if($7!~/^[0-9]+[.][0-9][0-9]$/ || $7+0>100)return "no_validation"
    return "eligible"
}
BEGIN{
    FS=OFS="\t"
    train="4 5 6 12 13 14 15 34 35 36 37 38 39 40 41 43 44 45 46 67 68 69 70"
    nf=split(train,fields," ")
    split("strict core training",level," ")
    split("0 1 3 5 10 20 all",cap," ")
    split("timing teacher distillation no_final ambiguous no_start no_bank missing_settings no_validation duplicate eligible",flow," ")
    if(!view)view="table"
    need(view~/^(flow|arms|pairs|table|breakdown|chosen|effort)$/,"view")
}
FNR==1{
    file++
    need($1=="name" && (file==1?($2=="status" && $7=="linked_final"):\
      (file==2&&NF==71&&$7=="validation_pct"&&$22=="last_val_pct"&&$24=="starts"&&$67=="esigma")),"header or file order")
    next
}
file==1{
    need(NF==13 && !seen[$1]++ && $2~/^(partial|start-only|extra-start)$/,"unfinished row")
    uf[$2]++;un++
    if($2=="extra-start")linked[$7]=1
    next
}
{
    need(NF==71 && $1==sprintf("R%03d",++n) && $2~/^[1-9][0-9]*$/,"final row or order")
    id[n]=$1;size[n]=$2+0;group[n]=$3;epoch[n]=$4;rate[n]=$5;seed[n]=$6;bank[n]=$12
    side[n]=($3!="none"?"G":$28=="dense"?"U":"X")
    label[n]=$10 "/" $28 "/" $16 "/" $30 "/" $32
    why[n]=reason()
    if(why[n]!="eligible")next
    score[n]=int($7*100+.5);mismatch[n]=($7!=$22)
    # IDs, outcomes and width specifications are never match keys.
    sig="";strict=""
    for(i=2;i<=71;i++)if(i!=7&&i!=8&&i!=22&&i!=23){
        sig=sig "|" $i
        if(i!=2&&i!=3&&i!=11&&i!=27&&i!=42)strict=strict "|" $i
    }
    signature[n]=sig;mult[sig]++
    profile[1,n]=strict
    profile[2,n]=key(train " 16 31 17 32 33 56 29 28")
    profile[3,n]=key(train)
}
function avg(x,n){return n?sprintf("%.5f",x/n/100):"NA"}
function countarms(    i,t,b,k){
    if(view=="arms")print "id","side","sharing","slots","epochs","peak","seed","bank","model/pw/activation/norm/head","status","strict","core","training","validation_pct"
    for(i=1;i<=n;i++){
        if(why[i]=="eligible" && mult[signature[i]]>1)why[i]="duplicate"
        flowcount[why[i]]++
        if(why[i]=="eligible"){
            valid[i]=1;t=side[i];arms[t]++;different+=mismatch[i]
            for(b=1;b<=3;b++){
                k=profile[b,i]
                if(!num[b,k])num[b,k]=++blocks[b]
                block[b,i]=num[b,k];k=block[b,i]
                cnt[b,k,t]++;K[b,t,k,size[i]]=1
            }
        }
        if(view=="arms")print id[i],side[i],group[i],size[i],epoch[i],rate[i],seed[i],bank[i],label[i],why[i],block[1,i]+0,block[2,i]+0,block[3,i]+0,(valid[i]?sprintf("%.2f",score[i]/100):"NA")
    }
    if(view=="flow"){
        print "unfinished",un,"partial",uf["partial"],"start-only",uf["start-only"],"extra-start",uf["extra-start"]
        print "final_records",n
        for(i=1;i<=11;i++)print flow[i],flowcount[flow[i]]+0
        print "G",arms["G"],"U",arms["U"],"X",arms["X"],"last_validation_differences",different+0
        print "side","level","key_union","shared_keys","exact_size_key_union","shared_size_keys","only_side","only_ordinary"
    }
}
function coverage(t,b,  k,j,i,r,a,c,common,both,sa,su){
    for(k=1;k<=blocks[b];k++){
        a=cnt[b,k,t];c=cnt[b,k,"U"]
        if(a||c)common++
        if(a&&c)both++
    }
    for(i=1;i<=n;i++)if(valid[i]&&(side[i]==t||side[i]=="U")){
        k=block[b,i];r=size[i]
        if(visited[t,b,k,r]++)continue
        a=K[b,t,k,r];c=K[b,"U",k,r]
        if(a&&c)j++;else if(a)sa++;else su++
    }
    print t,level[b],common+0,both+0,j+sa+su,j+0,sa+0,su+0
}
function record(g,i,j,   x){
    if(!bn[g]++)by[++nb]=g
    x=score[i]-score[j]
    bsum[g]+=x
    if(x>0)bw[g]++;else if(x<0)bl[g]++;else bt[g]++
}
function breakdown(i,j,   k,g,p){
    k=block[3,i]
    record("key/" k "/" epoch[i] "ep/seed" seed[i] "/lr" rate[i],i,j)
    record("sharing/" group[i],i,j)
    record("size/" (size[i]<size[j]?"smaller":size[i]>size[j]?"larger":"equal"),i,j)
    # Initial order is structured ID then ordinary ID. Stable sort by gap.
    g=size[i]-size[j];if(g<0)g=-g
    p=++edges
    while(p>1 && gap[p-1]>g){gap[p]=gap[p-1];left[p]=left[p-1];right[p]=right[p-1];p--}
    gap[p]=g;left[p]=i;right[p]=j
}
function contrasts(t,b,u,   i,j,r,k,x,den,ctx,tot,ns,nu,ne,w,tie,l,nk,mean,lim){
    ctx=t SUBSEP b SUBSEP u
    for(i=1;i<=n;i++)if(valid[i]&&side[i]==t){
        k=block[b,i]
        for(j=1;j<=n;j++)if(valid[j]&&side[j]=="U"&&block[b,j]==k){
            r=size[i]-size[j];if(r<0)r=-r
            den=size[i]<size[j]?size[i]:size[j]
            if(u!=7 && r*100>cap[u]*den)continue
            x=score[i]-score[j]
            if(!included[ctx,i]++)ns++
            if(!included[ctx,j]++)nu++
            ne++;tot+=x;per[ctx,k]+=x;number[ctx,k]++
            if(x>0)w++;else if(x<0)l++;else tie++
            if(view=="pairs"&&b==3&&u==7)
                print t,k,id[i],id[j],group[i],epoch[i],rate[i],seed[i],size[i],size[j],sprintf("%.4f",100*r/den),(block[1,i]==block[1,j]),(block[2,i]==block[2,j]),sprintf("%.2f",score[i]/100),sprintf("%.2f",score[j]/100),sprintf("%.2f",x/100)
            if((view=="breakdown"||view=="chosen")&&b==3&&u==4)breakdown(i,j)
        }
    }
    for(k=1;k<=blocks[b];k++)if(number[ctx,k]){nk++;mean+=per[ctx,k]/number[ctx,k]}
    if(view=="table")print t,level[b],cap[u],nk+0,ns+0,nu+0,ne+0,w+0,tie+0,l+0,avg(mean,nk),avg(tot,ne)
}
function greed(t,   i,j,k,p,m){
    for(p=1;p<=edges;p++){
        i=left[p];j=right[p]
        if(used[t,i]||used[t,j])continue
        used[t,i]=used[t,j]=1
        record("greedy",i,j)
        k=block[3,i];gp[t,k]+=score[i]-score[j];gn[t,k]++
        if(view=="chosen")print t,k,id[i],id[j],size[i],size[j],sprintf("%.2f",(score[i]-score[j])/100)
    }
    for(k=1;k<=blocks[3];k++)if(gn[t,k]){m++;gmean[t]+=gp[t,k]/gn[t,k]}
    for(p=1;p<=nb;p++){
        k=by[p]
        if(view=="breakdown")print t,k,bn[k],bw[k]+0,bt[k]+0,bl[k]+0,avg(bsum[k],bn[k]),(k=="greedy"?avg(gmean[t],m):"NA")
        delete bn[k];delete bw[k];delete bt[k];delete bl[k];delete bsum[k]
    }
    nb=edges=0
}
function ordered(c,v,   p){
    p=++items[c]
    while(p>1&&values[c,p-1]>v){values[c,p]=values[c,p-1];p--}
    values[c,p]=v;sum[c]+=v
}
# P(highest rank r in a uniform k-subset) = C(r-1,k-1)/C(n,k).
function best(c,k,   r,q,p,v){
    q=items[c];p=k/q
    for(r=q;r>=k;r--){
        v+=p*values[c,r]
        if(r>k)p*=(r-k)/(r-1)
    }
    return v
}
function effort(t,   i,j,k,z,a,o,na,no,m,typ,eq,raw,st,se,sr,nbins){
    for(i=1;i<=n;i++)if(valid[i]&&(side[i]==t||side[i]=="U")){
        k=block[3,i];z=50*int((size[i]-1)/50)+1
        if(!listed[t,k,z]++){ek[t,++bins[t]]=k;ez[t,bins[t]]=z}
        ordered(t SUBSEP k SUBSEP z SUBSEP side[i],score[i])
    }
    for(j=1;j<=bins[t];j++){
        k=ek[t,j];z=ez[t,j]
        a=t SUBSEP k SUBSEP z SUBSEP t;o=t SUBSEP k SUBSEP z SUBSEP "U"
        na=items[a];no=items[o];if(!na||!no)continue
        m=na<no?na:no
        typ=sum[a]/na-sum[o]/no;eq=best(a,m)-best(o,m);raw=values[a,na]-values[o,no]
        st+=typ;se+=eq;sr+=raw;nbins++
        print t,k,z,z+49,na,no,m,avg(typ,1),avg(eq,1),avg(raw,1)
    }
    print t,"mean","-","-","-","-",nbins+0,avg(st,nbins),avg(se,nbins),avg(sr,nbins)
}
END{
    if(err)exit 1
    need(un==19 && n==157 && file==2,"record count")
    countarms()
    if(view=="table")print "side","level","max_gap_pct","keys","side_arms","ordinary_arms","edges","wins","ties","losses","equal_key_pp","edge_pp"
    if(view=="pairs")print "side","key","side_id","ordinary_id","sharing","epochs","peak","seed","side_slots","ordinary_slots","gap_pct","strict","core","side_val","ordinary_val","delta_pp"
    if(view=="breakdown")print "side","group_5pct","edges","wins","ties","losses","edge_pp","greedy_equal_key_pp"
    if(view=="chosen")print "side","key","side_id","ordinary_id","side_slots","ordinary_slots","delta_pp"
    if(view=="effort")print "side","key","low","high","side_arms","ordinary_arms","k_or_bins","typical_pp","equal_search_pp","observed_best_pp"
    for(sidx=1;sidx<=2;sidx++){
        sidecode=sidx==1?"G":"X"
        for(lev=1;lev<=3;lev++){
            if(view=="flow")coverage(sidecode,lev)
            if(view=="table")for(u=1;u<=7;u++)contrasts(sidecode,lev,u)
        }
        if(view=="pairs")contrasts(sidecode,3,7)
        if(view=="breakdown"||view=="chosen"){contrasts(sidecode,3,4);greed(sidecode)}
        if(view=="effort")effort(sidecode)
    }
}
