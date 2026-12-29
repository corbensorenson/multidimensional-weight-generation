# Independent two-pass calculation on the saved rows. One bank and target
# form a pair across arms. Folds and the two endpoints are never pooled.
function fail(message) {
    print FILENAME ":" FNR ": " message > "/dev/stderr"
    failed = 1
    exit 1
}
function absval(x) { return x < 0 ? -x : x }
function check(got, want, what) {
    if (absval(got - want) > 1e-10 * (1 + absval(want))) fail(what)
}
BEGIN {
    setting[1] = setting[8] = 0
    field["old"] = 7
    field["near"] = 8
    field["span"] = 9
    field["within"] = 10
    field["clean"] = 11
    field["cross"] = 13
}
FILENAME == "choice" {
    if (NF != 2 || $1 !~ /^[2-7]$/ || $1 in setting ||
        $2 !~ /^([0-9]|10|11)$/) fail("invalid development choice")
    setting[$1] = $2
    next
}
FILENAME == "set3/scores" || FILENAME == "set4/scores" {
    f = (FILENAME == "set3/scores" ? 3 : 4)
    u = $2
    b = $3
    e = $5
    if (NF != 14 || $1 != f || u < 1 || u > 256 || u != int(u) ||
        !(b in setting) || $4 != setting[b] || e !~ /^[01]$/ ||
        seen[f,u,b,e]++) fail("invalid score key or setting")
    if ($6 <= 0 || $14 != 35) fail("invalid acquired error or rank")
    check($9 + $10, $11, "clean error decomposition")
    check($11 + $12 + $13, $6, "observed error decomposition")
    for (j = 6; j <= 13; j++) score[f,u,b,e,j] = $j
    rows++
    next
}
$1 == "level" || $1 == "contrast" {
    f = $2
    e = $3
    name = $4
    if (rows != 8192 || f !~ /^[34]$/ || e !~ /^[01]$/ ||
        reported[$1,f,e,name]++) fail("missing or duplicate records")
    if ($1 == "level") {
        if (NF != 13 || !(name in setting) || $13 != 35) fail("invalid level")
        for (j = 6; j <= 13; j++) {
            total = 0
            for (u = 1; u <= 256; u++) total += score[f,u,name,e,j]
            check($(j-1), total / 256, "level " name ", column " j)
        }
        levels++
        next
    }
    if (NF != 10 || $5 != 256) fail("invalid contrast")
    ratio = name ~ /^(4v[12358]|7v6)$/
    if (!ratio && !(name in field)) fail("unexpected contrast")
    a = substr(name,1,1)
    b = substr(name,3,1)
    total = positive = 0
    for (u = 1; u <= 256; u++) {
        if (ratio)
            x[u] = 100 * (1 - score[f,u,a,e,6] / score[f,u,b,e,6])
        else
            x[u] = score[f,u,3,e,field[name]] - score[f,u,4,e,field[name]]
        total += x[u]
        positive += (x[u] > 0)
    }
    mean = total / 256
    ss = 0
    for (u = 1; u <= 256; u++) ss += (x[u] - mean)^2
    sd = sqrt(ss / 255)
    d = 2.254715518617074 * sd / 16
    check($6, mean, name " mean")
    check($7, mean - d, name " lower bound")
    check($8, mean + d, name " upper bound")
    check($9, sd, name " standard deviation")
    if ($10 != positive) fail(name " positive count")
    if (e == 0 && name == "4v3") {
        passes += (mean - d > 5)
        drops += (mean + d <= 5)
    }
    if (name == "7v6" && mean + d >= 0) fail("matched-fold reversal lost")
    if (name == "4v8" && mean + d >= 0) fail("physical comparison lost")
    if (name == "4v3" || name == "7v6" || name == "4v8")
        printf "%-7s %-8s %s  %7.2f%% [%6.2f, %6.2f]  %3d/256 positive\n", \
            (f == 3 ? "main" : "changed"), (e ? "CPU" : "exposure"), \
            name, mean, mean - d, mean + d, positive
    contrasts++
    next
}
$1 == "decision" {
    decision = passes == 2 ? "PASS" : (drops == 2 ? "DROP" : "UNCLEAR")
    if (NF != 2 || decisions++ || $2 != decision) fail("decision mismatch")
    next
}
{ fail("unexpected record") }
END {
    if (failed) exit 1
    if (rows != 8192 || levels != 32 || contrasts != 48 || decisions != 1)
        fail("incomplete evidence")
    print "Calibration verified 8192 scores, 32 levels and 48 contrasts."
    print "Full recipe " decision ". Matched folds favor fitted readings. Physical reference beats arm 4."
}
