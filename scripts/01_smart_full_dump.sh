#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
smartctl -x "$DEV" 2>&1 || smartctl -d sat -x "$DEV" 2>&1 || smartctl -d sntrealtek -x "$DEV" 2>&1 || smartctl -d sntjmicron -x "$DEV" 2>&1
