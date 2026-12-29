{a=$3$4; n[a]++; early[a]+=$5; full[a]+=$6; cpu[a]+=$7}
END{for(a in n) print a,n[a],early[a],full[a],cpu[a]}
