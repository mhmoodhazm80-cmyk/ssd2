#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
echo "--- Reading sector 0 ---"
dd if="$DEV" of=/dev/null bs=512 count=1 iflag=direct status=none && echo "HEAD OK" || echo "HEAD FAIL"
SECS=$(blockdev --getsz "$DEV" 2>/dev/null || echo 0)
if [ "$SECS" -gt 8 ]; then
  dd if="$DEV" of=/dev/null bs=512 skip=$((SECS-1)) count=1 iflag=direct status=none && echo "TAIL OK" || echo "TAIL FAIL"
fi
