#!/usr/bin/env bash
CTRL="${1:?Usage: $0 /dev/nvme0}"
nvme reset "$CTRL"
sleep 2
nvme list
