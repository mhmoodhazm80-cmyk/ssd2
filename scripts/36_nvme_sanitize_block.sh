#!/usr/bin/env bash
CTRL="${1:?Usage: $0 /dev/nvme0}"
nvme sanitize "$CTRL" --sanact=2
sleep 4
nvme sanitize-log "$CTRL"
