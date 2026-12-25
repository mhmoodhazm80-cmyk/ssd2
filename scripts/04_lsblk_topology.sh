#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
lsblk -b -o NAME,MODEL,SERIAL,SIZE,RO,STATE,TRAN,LOG-SEC,PHY-SEC,TYPE "$DEV"
