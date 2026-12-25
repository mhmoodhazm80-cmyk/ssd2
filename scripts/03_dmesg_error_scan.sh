#!/usr/bin/env bash
NAME="$(basename "${1:-sdb}")"
dmesg | grep -iE "$NAME|ata[0-9]|COMRESET|FPDMA|Buffer I/O|Medium Error|UAS|nvme" | tail -n 80
