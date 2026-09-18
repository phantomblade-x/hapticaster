# HaptiCaster V2 Architecture

## System

```text
Phone -- Bluetooth A2DP --> ESP32-WROOM-32 radio MCU
Headphones <-- Bluetooth A2DP -- ESP32-WROOM-32 radio MCU
                                      |
                                      | I2S audio, UART control
                                      v
                               ESP32-S3 application MCU
                                      |
                                      v
                               PCM5102A DAC -> amplifier -> transducers
```

The original ESP32 handles Classic Bluetooth and SBC transport. The ESP32-S3 handles the application workload: PCM buffering, delay, DSP, user interface, Wi-Fi, profiles, and the DAC output.

## Inter-chip audio

- Radio MCU is the I2S master.
- Application MCU is the I2S receiver/slave.
- Initial format: 44.1 kHz, 16-bit, stereo, Philips I2S.
- Signals: BCLK, LRCLK/WS, DATA, and common ground.

The application MCU must maintain an independent DAC I2S output. The radio-to-app I2S input and app-to-DAC I2S output must not share an electrical bus unless the design explicitly adds bus isolation.

## Inter-chip control

UART is 115200 baud, 8-N-1, crossed TX/RX, with a shared ground. Messages are newline-terminated ASCII and use `TAG:PAYLOAD`.

The S3 remains useful as a standalone DAC/delay prototype while the radio firmware is developed separately.

## Build phases

1. Validate A2DP sink and source on the original ESP32.
2. Add radio I2S output and verify direct DAC playback.
3. Move the audio path through the S3 and verify pass-through.
4. Enable the S3 delay and DSP pipeline.
5. Add UART status and AVRCP forwarding.
6. Add encoder, LCD, NVS profiles, web UI, and OTA.
