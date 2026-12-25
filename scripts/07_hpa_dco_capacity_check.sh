#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
hdparm -N "$DEV"
hdparm --dco-identify "$DEV" 2>&1 || true
