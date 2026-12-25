#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
umount ${DEV}?* 2>/dev/null || true
wipefs -a -f "$DEV"
