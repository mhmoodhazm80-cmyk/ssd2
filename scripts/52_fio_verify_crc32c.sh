#!/usr/bin/env bash
DEV="${1:?Usage: $0 /dev/sdX}"
fio --name=genius_qc --filename="$DEV" --rw=write --bs=1M --size=4G --direct=1 --verify=crc32c --do_verify=1
