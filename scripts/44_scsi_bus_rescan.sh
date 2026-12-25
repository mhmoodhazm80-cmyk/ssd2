#!/usr/bin/env bash
for h in /sys/class/scsi_host/host*/scan; do
  echo "- - -" > "$h" 2>/dev/null || true
done
udevadm settle
