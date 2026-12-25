#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
sg_format --format --size=512 "$DEV"
