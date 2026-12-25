#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
smartctl -i "$DEV" | grep -qiE "RTS573|RTS576|MAS0902|MAS1102|MAP1202|MAP1602|YS9082" && echo "MATCH: ECONOMY_CONTROLLER_ROM -> Identify NAND with flash_id and flash with vendor MPTool."
