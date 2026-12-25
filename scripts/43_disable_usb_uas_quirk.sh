#!/usr/bin/env bash
VIDPID="${1:?Usage: $0 152d:0578}"
echo "options usb-storage quirks=${VIDPID}:u" > /etc/modprobe.d/genius-disable-uas.conf
echo "Saved quirk for $VIDPID — reconnect USB adapter."
