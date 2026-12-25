#!/usr/bin/env bash
if [ -f /sys/module/nvme_core/parameters/default_ps_max_latency_us ]; then
  echo 0 > /sys/module/nvme_core/parameters/default_ps_max_latency_us 2>/dev/null || true
fi
echo "For permanent boot add: nvme_core.default_ps_max_latency_us=0"
