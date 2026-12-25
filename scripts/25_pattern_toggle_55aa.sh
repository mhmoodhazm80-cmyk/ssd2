#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
yes $'\x55\xaa' | dd of="$DEV" bs=1M count=256 oflag=direct conv=fsync status=progress
