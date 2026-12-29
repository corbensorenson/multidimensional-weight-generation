. ./environment.sh
test "$1" = 1 || test "$1" = 2
for idx in "$1" $(($1+2)) $(($1+4)) $(($1+6)) $(($1+8));do
 for j in 0 1 2 3 4; do
  a=$(awk -v i="$idx" -v j="$j" 'BEGIN{print substr("NLPZA",(i-1+j)%5+1,1)}')
  id=$(printf "%s%02d" "$a" "$idx")
  shasum -a 256 --quiet -c LOCK
  date -u '+%FT%TZ' > "runs/$id.start"
  rc=0
  /usr/bin/time -lp ./study fit "$id" >"runs/$id.log" 2>"runs/$id.cost" || rc=$?
  date -u '+%FT%TZ' > "runs/$id.end"
  echo "$rc" > "runs/$id/exit"
  printf '%s %s %s\n' "$id" "$rc" "$(cat "runs/$id.end")"
 done
done
