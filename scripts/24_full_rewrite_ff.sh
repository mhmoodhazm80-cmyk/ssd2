#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
tr '\000' '\377' < /dev/zero | dd of="$DEV" bs=4M oflag=direct conv=fsync status=progress
