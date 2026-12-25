#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
blkdiscard -f -v "$DEV"
