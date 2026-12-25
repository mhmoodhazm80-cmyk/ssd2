#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/nvme0}"
nvme id-ctrl "$DEV" | grep -iE "mn|sn|fr|tnvmcap|oacs|sanicap"
nvme smart-log "$DEV"
