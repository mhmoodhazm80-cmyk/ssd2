#!/usr/bin/env bash
lsusb
udevadm info --query=all --name="${1:-/dev/sdb}" | grep -iE "ID_BUS|ID_VENDOR|ID_MODEL|ID_SERIAL|USB"
