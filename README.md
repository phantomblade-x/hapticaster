# HaptiCaster Prototype

## V2 direction

The product architecture is moving to two MCUs: an original ESP32-WROOM-32
handles Classic Bluetooth A2DP, while the ESP32-S3 handles the application,
delay/DSP, UI, Wi-Fi, and PCM5102A output. See [docs/architecture.md](docs/architecture.md)
and [docs/uart-protocol.md](docs/uart-protocol.md).

## Verified hardware path

The ESP32-S3 drives the PCM5102A over I2S:

```text
GPIO14 -> BCK
GPIO15 -> LCK/WS
GPIO16 -> DIN
GND    -> GND
5V IN  -> 5 V supply
XSMT   -> A3V3 (unmuted)
SCK    -> unconnected
```

Connect `LROUT` and `ROUT` to a powered line input or headphone amplifier. The PCM5102A does not directly drive passive headphones, speakers, or haptic transducers.

## BLE control test

The device advertises as `HaptiCaster_Proto`. With a BLE GATT app, write UTF-8 text to the command characteristic ending in `0002`:

```text
delay=150
volume=100
tone=on
tone=off
```

The status characteristic ends in `0003`.

## Current firmware boundary

The PCM delay/output pipeline is ready for decoded PCM input through `PcmAudioPipeline::submit_pcm()`. The current tone generator is only a hardware test source. A BLE Audio sink/source transport and LC3 codec integration still need to provide the real PCM stream.

The V2 radio firmware is intentionally not present yet. It should be developed
and tested on an original ESP32-WROOM-32 board when the radio boards arrive.
