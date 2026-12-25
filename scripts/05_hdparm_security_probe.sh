#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
hdparm -I "$DEV" | grep -iE "Model|Firmware|Serial|frozen|locked|enabled|erase|sanitize|TRIM|supported"
