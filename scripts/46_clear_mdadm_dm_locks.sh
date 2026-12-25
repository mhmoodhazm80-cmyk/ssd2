#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
dmsetup remove_all 2>/dev/null || true
mdadm --stop --scan 2>/dev/null || true
mdadm --zero-superblock "$DEV" 2>/dev/null || true
