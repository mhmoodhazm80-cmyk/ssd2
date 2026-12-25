#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
dd if=/dev/zero of="$DEV" bs=1M count=64 oflag=direct conv=fsync status=progress
TOTAL_MB=$(( $(blockdev --getsz "$DEV") / 2048 ))
if [ "$TOTAL_MB" -gt 128 ]; then
  dd if=/dev/zero of="$DEV" bs=1M seek=$((TOTAL_MB - 64)) count=64 oflag=direct conv=fsync status=progress
fi
