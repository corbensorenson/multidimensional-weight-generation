. ./environment.sh
test "$(shasum -a 256 <LOCK|cut -c1-64)" = "$1"
shasum -a 256 --quiet -c LOCK
./study pre
mkdir runs
date -u '+%FT%TZ' > runs/begin
sh lane.sh 1 >runs/odd.log 2>runs/odd.err & odd=$!
sh lane.sh 2 >runs/even.log 2>runs/even.err & even=$!
x=0; y=0
wait "$odd" || x=$?
wait "$even" || y=$?
echo "$x $y" >runs/lanes
test "$x $y" = "0 0"
date -u '+%FT%TZ' > runs/end
shasum -a 256 --quiet -c LOCK
./study audit > runs/audit
shasum -a 256 LOCK runs/???/final.bin runs/???/receipt runs/???/exit runs/???.cost runs/lanes runs/audit > FITS
test "$(wc -l < FITS)" -eq 203
shasum -a 256 --quiet -c FITS
shasum -a 256 FITS > FITS.sha256
cat runs/audit FITS.sha256
