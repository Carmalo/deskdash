#!/bin/bash
# Tells the desk dashboard what Claude Code is doing. Usage: deskdash-ping.sh prompt|stop
# Fire and forget: prints nothing (hook stdout can reach Claude's context) and always exits 0.
event="$1"
host="${DESKDASH_HOST:-deskdash.local}"
case "$event" in
  prompt|stop) ;;
  *) exit 0 ;;
esac
nohup curl -s -o /dev/null --max-time 8 "http://${host}/claude?event=${event}" >/dev/null 2>&1 &
exit 0
