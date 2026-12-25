#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
blockdev --setrw "$DEV" 2>/dev/null || true
MARK="GENIUS_VERIFY_$(date +%s)"
echo "$MARK" | dd of="$DEV" bs=512 count=1 oflag=direct conv=notrunc status=none
sync
READBACK=$(dd if="$DEV" bs=512 count=1 iflag=direct status=none | tr -cd 'A-Za-z0-9_')
echo "Written: $MARK | Read: $READBACK"
