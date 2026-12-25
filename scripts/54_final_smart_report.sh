#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
SERIAL=$(lsblk -dn -o SERIAL "$DEV" 2>/dev/null | tr -cd 'A-Za-z0-9_-')
OUT="genius_report_${SERIAL:-drive}_$(date +%Y%m%d_%H%M%S).txt"
smartctl -x "$DEV" > "$OUT" 2>&1 || true
echo "Saved: $OUT"
