#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
if hdparm -I "$DEV" | grep -q "not[[:space:]]*frozen"; then
  echo "OK: NOT FROZEN"
else
  echo "FROZEN: Run 'systemctl suspend' for 5s and wake up, or hot-unplug SATA power."
fi
