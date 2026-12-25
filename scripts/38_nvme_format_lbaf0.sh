#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/nvme0n1}"
nvme format "$DEV" --lbaf=0 --ses=1 --force
