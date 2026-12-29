BEGIN{OFS="\t";print "law","gate","row","mean","lower95","upper95","lowerAdj","upperAdj","rule","decision"}
function emit(g,v,op,b){print $2,g,$3,$5,$6,$7,$8,$9,op b,((op=="<"?v<b:op==">="?v>=b:v>b)?"pass":"miss");n++}
$1=="I" && $2<2 {
 if($3~/^TX[FHD]_((early)|(u16))$/)emit("transfer",$8,">",0)
 if($3~/^(TX[RY]|P[RHY])_early$/)emit("attribution",$8,">",0)
 if($3~/^[PC][NF]_early$/)emit("practical",$8,">",($3=="PF_early"?3:0))
 if($3~/^[PC][NF]_full$/)emit("practical",$8,($3~/^C/?">=":">"),-1)
 if($3~/^PG_(gross|lost)$/)emit("practical",$9,"<",1)
 if($3~/^PW_(early|full|ret)$/)emit("smaller",$8,">",-1)
}
END{if(n!=48)exit 1}
