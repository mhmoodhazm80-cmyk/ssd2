#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
INFO=$(hdparm -N "$DEV" | grep -oE '[0-9]+/[0-9]+' | head -n1)
NATIVE=$(echo "$INFO" | cut -d/ -f2)
if [ -n "$NATIVE" ]; then
  hdparm -N "p$NATIVE" "$DEV"
fi
