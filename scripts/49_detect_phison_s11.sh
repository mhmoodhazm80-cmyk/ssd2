#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
smartctl -i "$DEV" | grep -qiE "SATAFIRM|PS3111|SBFM" && echo "MATCH: PHISON_S11_FIRMWARE_PANIC -> Run phison_flash_id.exe + repairS11/MPTool on Windows SATA."
