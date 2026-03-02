# ESP32-C3 Power Consumption Report

- **Chip**: ESP32-C3 (single-core RISC-V, 160 MHz)
- **Supply**: 3.3V direct (bypassing DC-DC)
- **Measurement**: Lab PSU ammeter, steady-state current
- **Console**: UART TX on GPIO 21 (external USB-UART adapter)

## Results

| #  | Test            | Description                              | Current (A) | Notes              |
|----|-----------------|------------------------------------------|------------:|--------------------|
| 1  | idle            | Baseline: no workload, CPU idle          |       0.020 |                    |
| 2  | wifi_connect    | WiFi STA connected, modem sleep OFF      |       0.080 |                    |
| 3  | wifi_scan       | Continuous WiFi AP scan                  | 0.040-0.090 | Varies with scan cycles |
| 4  | wifi_modem_min  | WiFi connected, modem sleep MIN          |       0.080 |                    |
| 5  | wifi_modem_max  | WiFi connected, modem sleep MAX          |       0.080 |                    |
| 6  | bt_scan         | BLE continuous active scan               |       0.070 |                    |
| 7  | bt_advertise    | BLE non-connectable advertising          |       0.050 |                    |
| 8  | cpu0_max        | Core 0 100% load, default freq (160 MHz) |       0.030 |                    |
| 9  | cpu0_80mhz      | Core 0 100% load, 80 MHz                 |       0.020 |                    |
| 10 | mem_ram         | RAM stress: malloc + memset + memcpy     |       0.020 |                    |
| 11 | mem_flash       | SPI flash continuous read                |       0.020 |                    |
| 12 | uart_tx         | UART TX continuous stream @ 115200       | 0.010-0.020 |                    |
| 13 | adc_read        | ADC oneshot continuous read              |       0.020 |                    |
| 14 | spi_master      | SPI master continuous TX @ 10 MHz        |       0.020 |                    |
| 15 | pwm             | LEDC PWM output, 5 kHz 50%               |       0.010 |                    |
| 16 | gpio_toggle     | GPIO toggle at max speed                 |       0.020 |                    |
| 17 | crypto_aes      | AES-256-CBC encryption loop (HW accel)   |       0.020 |                    |
| 18 | crypto_sha      | SHA-256 hashing loop (HW accel)          |       0.020 |                    |
| 19 | light_sleep     | Automatic light sleep                    |       0.000 | Below meter resolution |
| 20 | led_on          | LED constantly on                        |       0.020 |                    |
| 21 | full_load       | CPU + WiFi + SPI + AES + LED             |       0.090 | Maximum observed   |

## Summary

| Category          | Range (mA)  |
|-------------------|-------------|
| Light sleep       | ~0          |
| PWM only          | 10          |
| Idle / peripherals| 20          |
| CPU 100% (80 MHz) | 20          |
| CPU 100% (160 MHz)| 30          |
| BLE advertising   | 50          |
| BLE scan          | 70          |
| WiFi connected    | 80          |
| WiFi scan (peak)  | 90          |
| Full load (peak)  | 90          |

## Observations

- **WiFi is the dominant consumer**: connected WiFi draws 80 mA regardless of
  modem sleep setting (MIN and MAX showed no difference in this test -- likely
  because the measurement captures average current including TX bursts).
- **WiFi scan** peaks at 90 mA during active scanning, drops to 40 mA between
  scan cycles.
- **BLE advertising** (50 mA) is significantly cheaper than BLE scan (70 mA).
- **CPU load at 160 MHz** (30 mA) adds only 10 mA over idle (20 mA). Dropping
  to 80 MHz brings it back to idle-level current.
- **Peripherals** (UART, ADC, SPI, GPIO, crypto) add negligible current over
  the 20 mA idle baseline -- the hardware accelerators are very efficient.
- **Light sleep** drops current below the meter's 10 mA resolution.
- **Full load** (WiFi + CPU + SPI + AES + LED) peaks at 90 mA -- same as WiFi
  alone, confirming that WiFi TX bursts dominate the power budget.
