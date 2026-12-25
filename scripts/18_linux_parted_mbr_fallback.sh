#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
parted -s "$DEV" mklabel msdos mkpart primary ntfs 1MiB 100%
partprobe "$DEV" 2>/dev/null || true
sleep 1
PART="${DEV}$([[ "$DEV" == *nvme* ]] && echo 'p1' || echo '1')"
mkfs.ntfs -Q -L "GENIUS_SSD" "$PART"
