#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
hdparm --user-master u --security-set-pass GENIUS "$DEV"
hdparm --user-master u --security-erase-enhanced GENIUS "$DEV"
