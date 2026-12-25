#!/usr/bin/env python3
# Genius Battery Lab — Smart Battery (0x0B) SMBus Reader
import sys
try:
    from smbus2 import SMBus
except ImportError:
    print("Install: pip install smbus2")
    sys.exit(1)

BUS = int(sys.argv[1]) if len(sys.argv) > 1 else 0
with SMBus(BUS) as bus:
    design = bus.read_word_data(0x0B, 0x18)
    fcc    = bus.read_word_data(0x0B, 0x10)
    volt   = bus.read_word_data(0x0B, 0x09)
    cyc    = bus.read_word_data(0x0B, 0x17)
    health = round((fcc / design) * 100, 1) if design else 0
    print(f"Voltage: {volt} mV | Cycles: {cyc} | Design: {design} mAh | FCC: {fcc} mAh | Health: {health}%")
