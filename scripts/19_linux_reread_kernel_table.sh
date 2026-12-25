#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
sync
blockdev --rereadpt "$DEV" 2>/dev/null || true
partprobe "$DEV" 2>/dev/null || true
udevadm settle
