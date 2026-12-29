#!/bin/bash
# One server's side of the headless jobs (ue_headless.py puts it at <root>/bin/uejob and calls it over ssh as root).
# A job runs as an unprivileged number (Unreal refuses root; no account is made), in a systemd unit of its own inside
# uejobs.slice: a hard memory limit, a processor share far under everything else on the machine, no network, and only its
# own folder writable. (systemd takes no User= without an account: the unit drops to the number itself, by setpriv.) Nothing is installed or left enabled: a unit is gone when its job ends.
#   uejob start <id> <build> <timeout s> <memory GB> <program in the build> [args]   (@JOB@ in an arg: the job's folder)
#   uejob status | stop <id> | clean <id>
set -u
SELF=$(readlink -f "$0"); ROOT=$(cd "$(dirname "$SELF")/.." && pwd)
JUID=61234; SLICE=uejobs.slice
die() { echo "refused: $*" >&2; exit 3; }
name_ok() { [[ "$1" =~ ^[A-Za-z0-9][A-Za-z0-9._-]{0,63}$ ]] || die "bad name '$1'"; }
running() { systemctl list-units --plain --no-legend --state=active,activating 'uejob-*.service' | awk '{print $1}'; }

if [ "${1:-}" = _exec ]; then   # (inside the unit, as the job's number)
  J=$2; T=$3; shift 3; cd "$J" || exit 9; S=$(date +%s)
  timeout -k 20 "$T" "$@" >out.log 2>&1 </dev/null; RC=$?
  CG=/sys/fs/cgroup$(cut -d: -f3- /proc/self/cgroup); PEAK=$(cat "$CG/memory.peak" 2>/dev/null || echo 0)
  OOM=$(awk '$1=="oom_kill"{print $2}' "$CG/memory.events" 2>/dev/null); E=$(( $(date +%s) - S )); ST=failed
  [ "$RC" = 0 ] && ST=ok
  if [ "$RC" = 124 ] || { [ "$RC" = 137 ] && [ "$E" -ge "$T" ]; }; then ST=timeout; fi
  [ "${OOM:-0}" -gt 0 ] && ST=out_of_memory
  printf '{"status":"%s","exit":%d,"seconds":%d,"peak_mb":%d,"host":"%s"}\n' "$ST" "$RC" "$E" $((PEAK/1048576)) "$(hostname)" >result.tmp
  mv result.tmp result.json; exit 0
fi

. "$ROOT/host.conf"   # RUNS SLOTS MEM_GB RESERVE_GB CPU_PCT SWAP_GB (what a job may put on the swap past its memory limit; 0: it is stopped there)
case "${1:-}" in
start)
  [ $# -ge 6 ] || die "start needs id, build, timeout, memory, program"
  ID=$2; B=$3; T=$4; M=$5; EXE=$6; shift 6
  name_ok "$ID"; name_ok "$B"; [[ "$T" =~ ^[1-9][0-9]*$ && "$M" =~ ^[1-9][0-9]*$ ]] || die "timeout and memory are whole numbers"
  [ "$RUNS" = 1 ] || die "this server stores results only"
  [[ "$EXE" != /* && "/$EXE/" != */../* ]] || die "the program is a path inside the build"
  [ -x "$ROOT/builds/$B/$EXE" ] || die "no program $B/$EXE here"
  [ "$M" -le "$MEM_GB" ] || die "$M GB asked, $MEM_GB GB allowed here"
  exec 9>"$ROOT/.lock"; flock 9
  J="$ROOT/jobs/$ID"; [ -e "$J" ] && die "job $ID exists"
  N=0; OWED=0
  for U in $(running); do
    N=$((N+1)); L=$(systemctl show -P MemoryMax "$U"); C=$(systemctl show -P MemoryCurrent "$U")
    [[ "$L" =~ ^[0-9]+$ && "$C" =~ ^[0-9]+$ ]] && [ "$L" -gt "$C" ] && OWED=$((OWED + (L-C)/1048576))
  done
  [ "$N" -lt "$SLOTS" ] || die "busy ($N of $SLOTS running)"
  AV=$(awk '/^MemAvailable/{print int($2/1024)}' /proc/meminfo)
  [ $((AV-OWED)) -ge $(((M+RESERVE_GB)*1024)) ] || die "memory: $((AV-OWED)) MB free, $M GB and $RESERVE_GB GB spare needed"
  DF=$(df -Pm "$ROOT" | awk 'NR==2{print $4}'); [ "$DF" -ge 3072 ] || die "disk: $DF MB free"
  mkdir -m 750 "$J" && chown $JUID:$JUID "$J" || die "no job folder"
  A=(); for X in "$@"; do A+=("${X//@JOB@/$J}"); done
  systemctl set-property --runtime $SLICE CPUWeight=10 IOWeight=10
  if ! systemd-run --quiet --collect --unit="uejob-$ID" --slice=$SLICE \
    -p MemoryMax="${M}G" -p MemorySwapMax="${SWAP_GB:-0}G" -p OOMPolicy=continue -p CPUQuota="${CPU_PCT}%" -p Nice=10 -p TasksMax=512 \
    -p RuntimeMaxSec=$((T+60)) -p LimitCORE=0 -p LimitNOFILE=65536 -p LimitFSIZE=2G -p NoNewPrivileges=yes -p PrivateTmp=yes \
    -p PrivateNetwork=yes -p ProtectHome=yes -p ProtectSystem=strict -p ReadWritePaths="$J" --setenv=HOME="$J" \
    setpriv --reuid=$JUID --regid=$JUID --clear-groups --inh-caps=-all --bounding-set=-all --no-new-privs "$SELF" _exec "$J" "$T" "$ROOT/builds/$B/$EXE" "${A[@]}" 9>&-; then rmdir "$J"; die "systemd did not take the job"; fi
  echo "started $ID";;
status)
  echo "host $(hostname) runs=$RUNS slots=$SLOTS mem_gb=$MEM_GB free_mb=$(awk '/^MemAvailable/{print int($2/1024)}' /proc/meminfo) disk_mb=$(df -Pm "$ROOT" | awk 'NR==2{print $4}') load=$(cut -d' ' -f1 /proc/loadavg)"
  for D in "$ROOT"/builds/*/; do [ -d "$D" ] && echo "build $(basename "$D")"; done
  R=" $(running | tr '\n' ' ') "
  for D in "$ROOT"/jobs/*/; do [ -d "$D" ] || continue; I=$(basename "$D")
    if [[ "$R" == *" uejob-$I.service "* ]]; then echo "job $I running"; elif [ -f "$D/result.json" ]; then echo "job $I done $(cat "$D/result.json")"; else echo "job $I lost"; fi; done;;
stop) name_ok "${2:-}"; systemctl stop "uejob-$2.service";;
clean) name_ok "${2:-}"; running | grep -qxF "uejob-$2.service" && die "$2 is running"
  [ -d "$ROOT/jobs/$2" ] && [ ! -L "$ROOT/jobs/$2" ] || die "no job $2"; rm -rf --one-file-system -- "$ROOT/jobs/$2";;
*) die "start | status | stop | clean";;
esac
