#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
for i in 1 2 3; do
  echo "Retry $i/3..."
  dd if=/dev/zero of="$DEV" bs=1M count=8 oflag=direct status=none && echo "RECOVERED ON TRY $i" && exit 0
  sleep 5
done
exit 1
