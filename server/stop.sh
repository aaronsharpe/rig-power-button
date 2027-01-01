#!/bin/bash
# Unraid runs /boot/config/stop at the start of every clean shutdown or reboot.
# Tells the power box, so a clean stop looks different from a crash. Must never hold up the shutdown.
kind=shutdown
[[ $(runlevel 2>/dev/null) == *6 ]] && kind=reboot
for port in /dev/serial/by-id/usb-*_keyboard_heartbeat_*; do
  [[ -c $port ]] || continue
  timeout -k 1 3 bash -c 'stty -F "$1" raw -echo && echo "bye|$2" > "$1"' _ "$port" "$kind"
done
exit 0
