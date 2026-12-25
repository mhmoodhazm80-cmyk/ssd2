#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
sgdisk --zap-all "$DEV"
blockdev --rereadpt "$DEV" 2>/dev/null || true
