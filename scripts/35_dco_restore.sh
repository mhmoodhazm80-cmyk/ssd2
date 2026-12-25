#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
hdparm --yes-i-know-what-i-am-doing --dco-restore "$DEV"
