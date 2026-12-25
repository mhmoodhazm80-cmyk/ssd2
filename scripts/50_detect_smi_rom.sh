#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
smartctl -i "$DEV" | grep -qiE "SM2258|SM2259|SM2246|SMI MODEL" && echo "MATCH: SMI_ROM_MODE -> Run smi_flash_id.exe + matching SMI MPTool."
