#!/bin/bash
# Tells the power box that the server is alive. Run once a minute from cron on the Unraid server.
# Sends one line over USB:  hb|<array status>|<hottest array C>|<hottest mutt C>|<hottest cache C>
# Reads only the files Unraid keeps in RAM, so it never wakes a drive.
#   heartbeat.sh        send it
#   heartbeat.sh -n     only print the line

INI=${INI:-/var/local/emhttp}

# name, status, temp and error count of every assigned drive
drives=$(awk -F'"' '
  /^\["/    { if (n) print n, s, t, e; n=$2; s=t="-"; e=0 }
  /^status=/    { s=$2 }
  /^temp=/      { t=$2 }
  /^numErrors=/ { e=$2 }
  END       { if (n) print n, s, t, e }' "$INI/disks.ini") || exit 1

var() { sed -n "s/^$1=\"\(.*\)\"/\1/p" "$INI/var.ini"; }

# hottest drive whose name matches; "-" if none has a reading (spun down)
hottest() {
  awk -v re="$1" '$1 ~ re && $3 ~ /^[0-9]+$/ && $3+0 > m { m=$3+0 } END { print m ? m : "-" }' <<<"$drives"
}

state=$(var mdState) fs=$(var fsState) action=$(var mdResyncAction)
size=$(var mdResync) pos=$(var mdResyncPos)
pct=$(( ${size:-0} > 0 ? 100 * ${pos:-0} / size : 0 ))

# Empty slots are DISK_NP / DISK_NP_DSBL (the unused second parity), which are fine.
bad=$(awk '$2 ~ /DSBL|MISSING|WRONG|INVALID/ && $2 != "DISK_NP_DSBL"' <<<"$drives")
errors=$(awk '{ n += $4 } END { print n+0 }' <<<"$drives")

if   [[ ${size:-0} -gt 0 && $action == recon* ]]; then array="Rebuild $pct%"
elif [[ -n $bad ]];                               then array="DISK FAILED"
elif (( errors > 0 ));                            then array="Disk errors"
elif [[ ${size:-0} -gt 0 && $action == check* ]]; then array="Parity $pct%"
elif [[ ${size:-0} -gt 0 ]];                      then array="Busy $pct%"
elif [[ $state != STARTED || $fs != Started ]];   then array="Stopped"
else                                                   array="OK"
fi

line="hb|$array|$(hottest '^(parity|disk)[0-9]*$')|$(hottest '^mutt[0-9]*$')|$(hottest '^cache[0-9]*$')"
[[ $1 == -n ]] && { echo "$line"; exit; }

for port in /dev/serial/by-id/usb-*_keyboard_heartbeat_*; do
  [[ -c $port ]] || exit 1               # box not plugged in
  timeout 5 bash -c 'stty -F "$1" raw -echo && echo "$2" > "$1"' _ "$port" "$line" || exit 1
done
