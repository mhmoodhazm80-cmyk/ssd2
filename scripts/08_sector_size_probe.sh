#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
echo "Logical:  $(blockdev --getss "$DEV")"
echo "Physical: $(blockdev --getpbsz "$DEV")"
echo "Total sz: $(blockdev --getsz "$DEV") sectors"
