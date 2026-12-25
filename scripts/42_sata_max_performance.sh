#!/usr/bin/env bash
for p in /sys/class/scsi_host/host*/link_power_management_policy; do
  echo max_performance > "$p" 2>/dev/null || true
done
