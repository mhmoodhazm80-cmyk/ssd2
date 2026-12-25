#!/usr/bin/env bash
CTRL="${1:?Usage: $0 /dev/nvme0}"
nvme sanitize "$CTRL" --sanact=4
sleep 3
nvme sanitize-log "$CTRL"
