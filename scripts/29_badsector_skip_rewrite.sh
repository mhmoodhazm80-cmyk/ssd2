#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
dd if=/dev/zero of="$DEV" bs=1M count=512 conv=noerror,sync oflag=direct status=progress
