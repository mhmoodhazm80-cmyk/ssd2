#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
TOTAL_MB=$(( $(blockdev --getsz "$DEV") / 2048 ))
if [ "$TOTAL_MB" -gt 256 ]; then
  dd if=/dev/zero of="$DEV" bs=1M seek=$((TOTAL_MB - 256)) count=256 oflag=direct conv=fsync status=progress
fi
