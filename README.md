# Embedded Sensor Core

A dependency-free C99 sensor-processing core for constrained embedded devices:
sample ring buffer, calibration and scaling, averaging/min/max, CRC-16/CCITT,
packet framing and a low-power state machine.

## Why this exists

Wireless sensor products fail at the small, testable primitives: samples
overwrite before they are read, calibration drifts, a packet is accepted with a
bad CRC, or a device wakes from the wrong power state. This library keeps those
rules explicit and testable on the host before they reach firmware.

## Features

- Fixed-capacity sample ring with FIFO pop and overwrite-on-full behavior
- Offset + Q16 scaling calibration with saturation
- Integer average, minimum and maximum helpers
- CRC-16/CCITT (0x1021) with a known-vector test
- Explicit packet framing: magic, version, type, length, payload, CRC
- Decode rejects bad magic, bad CRC, bad length and truncated frames
- Low-power state machine: init → idle → active/sleep → idle
- 16 host-side tests, C99, no dynamic allocation
- CMake build and GitHub Actions CI

## Build and test

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## API

See `src/sensor_core.h`. The library performs no I/O and does not depend on an
RTOS, HAL or vendor SDK, so it can be dropped into a firmware target and tested
on the host.

## Honest scope

This is a tested portable C core, not a complete firmware product. It does not
include radio drivers, BLE stacks, PCB/RF design, bootloaders, OTA updates or
hardware-in-the-loop tests. The README does not claim shipped-device usage.
