#!/usr/bin/env bash
NAME="$(basename "${1:?Usage: $0 /dev/sdX}")"
if [ -f "/sys/block/$NAME/device/queue_depth" ]; then
  echo 1 > "/sys/block/$NAME/device/queue_depth"
  echo "queue_depth set to $(cat /sys/block/$NAME/device/queue_depth)"
fi
