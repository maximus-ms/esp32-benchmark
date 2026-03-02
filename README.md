# ESP32 Benchmark Power Consumption Tester

Firmware for measuring ESP32 power consumption in various operating modes.
Feed 3.3 V directly to the board (bypassing the on-board DC-DC converter)
and read current from a lab power supply or current meter.

## Supported Chips

| Chip     | Cores | WiFi | BLE | PSRAM | Max MHz |
|----------|-------|------|-----|-------|---------|
| ESP32    | 2     | yes  | yes | yes   | 240     |
| ESP32-S2 | 1     | yes  | --  | yes   | 240     |
| ESP32-S3 | 2     | yes  | yes | yes   | 240     |
| ESP32-C3 | 1     | yes  | yes | --    | 160     |
| ESP32-C6 | 1     | yes  | yes | --    | 160     |
| ESP32-H2 | 1     | --   | yes | --    | 96      |

Tests unavailable on a given chip (BT on S2, dual-core on C3, PSRAM on
C3, WiFi on H2, ...) are **automatically excluded** at compile time.

## Quick Start

```bash
source ~/esp/esp-idf/export.sh

idf.py set-target esp32c3      # or esp32, esp32s2, esp32s3, esp32c6, esp32h2
idf.py menuconfig              # -> "Benchmark Configuration" (optional)
idf.py build flash monitor
```

## How It Works

On boot the firmware prints chip info and the full test plan:

```
========================================
 ESP32 Power Benchmark Tester
========================================
 Chip   : ESP32-C3 rev 4, 1 core(s)
 Flash  : 4096 KB
 Heap   : 280 KB free
 WiFi   : yes
 BLE    : yes
 Console: UART TX GPIO 21 @ 115200 baud
========================================

Tests: 20 total. Press button to advance.
LED blinks = test number (1-based).

   1. idle                 Baseline: no workload, CPU idle
   2. wifi_connect         WiFi STA connected to AP, modem sleep OFF
   3. wifi_scan            Continuous WiFi AP scan
   ...
```

Then it starts the **first test** and announces it in the console:

```
----------------------------------------
[1/20] idle
  Baseline: no workload, CPU idle
----------------------------------------
```

**Press the button** to advance to the next test. The LED blinks N times
(N = test number) and the next test starts. After the last test it wraps
around to #1.

If the current test is **deep sleep**, the button wakes the chip and
automatically advances to the next test.

## Disabling Tests

By default **all tests** available on the target chip are enabled.
To disable specific tests:

```
idf.py menuconfig -> Benchmark Configuration -> Enabled Tests
```

Uncheck any test you don't need, rebuild, and flash. The test list
shrinks accordingly.

## Editing the Benchmark List

The test list is generated from Kconfig toggles in `main/bench_list.c`.
To add custom profiles, add entries directly to the array (use `#ifdef`
guards for chip-specific features).

## Wiring

All pins are configurable via menuconfig. Defaults per chip:

| Signal        | ESP32 | S2/S3 | C3   | C6/H2 |
| ------------- | ----- | ----- | ---- | ----- |
| Button        | 0     | 0     | 9    | 9     |
| LED           | 2     | 2/48  | 8    | 8     |
| UART TX bench | 4     | 17    | 21   | 7     |
| SPI MOSI      | 23    | 35    | 7    | 22    |
| SPI CLK       | 18    | 36    | 6    | 21    |
| SPI CS        | 5     | 34    | 10   | 20    |
| PWM           | 15    | 37    | 3    | 3     |
| GPIO toggle   | 12    | 38    | 4    | 4     |

## Console and Logging

By default the console is routed to a **dedicated UART TX pin** (not USB).
This lets you read logs during power measurement without affecting the
current reading.

Connect an external USB-UART adapter (CP2102, CH340, FTDI) powered from
the PC's USB -- only the TX wire and GND go to the ESP module:

```
                  ┌───────────────┐
Lab PSU 3.3V ─[A]─┤ 3V3        TX ├──── RX on USB-UART adapter ── USB ── PC
                  ├               ┤                  │
              GND─┤ GND       GND ├──────────────────┘
                  ├           BTN ├──── button
                  ├           LED ├──── LED
                  └───────────────┘
                   [A] = ammeter
```

The adapter is powered by the PC, not by the PSU. Current through the
UART TX line is negligible (< 1 uA into the adapter's RX input impedance).

Default console TX pin per chip:

| Chip     | Console TX GPIO |
|----------|-----------------|
| ESP32    | 1               |
| ESP32-S2 | 43              |
| ESP32-S3 | 43              |
| ESP32-C3 | 21              |
| ESP32-C6 | 16              |
| ESP32-H2 | 24              |

To change the pin or baud rate:

```
idf.py menuconfig -> Component config -> ESP System Settings
  -> Channel for console output -> Custom UART
  -> UART TX on GPIO#
  -> UART console baud rate
```

### Disabling console (measurement without wires)

To run with zero external connections (LED-only indication):

```
idf.py menuconfig -> Component config -> ESP System Settings
  -> Channel for console output -> None
```

Rebuild and flash. No UART output, no USB, pure 3.3 V supply measurement.

## Power Measurement Setup

```
Lab PSU 3.3V ──[A]── 3V3 pin on ESP module
                │
               GND
```

Set 3.3 V constant voltage. Read current directly. Disconnect or bypass
the on-board USB/UART bridge and voltage regulator.
