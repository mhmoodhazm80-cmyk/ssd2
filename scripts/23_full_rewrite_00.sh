#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
dd if=/dev/zero of="$DEV" bs=4M oflag=direct conv=fsync status=progress
