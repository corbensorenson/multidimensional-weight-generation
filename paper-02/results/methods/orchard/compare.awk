function abs(x){return x<0?-x:x}
NR==FNR{if($1=="I"){k=$2" "$3;n[k]=$4;m[k]=$5;lo[k]=$8;hi[k]=$9}next}
{k=$1" "$2;if(n[k]!=$3||abs(m[k]-$4)>1e-7||abs(lo[k]-$5)>1e-7||abs(hi[k]-$6)>1e-7){print "mismatch",k;bad++}checks++}
END{print checks,"verified means and bounds",bad+0,"mismatches";if(checks<750||bad)exit 1}
