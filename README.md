# HaptiCaster

**Bluetooth audio bridge with per-device latency-compensated haptic output.**

HaptiCaster receives Bluetooth audio from any source (phone, tablet, laptop),
forwards it to Bluetooth headphones, and simultaneously outputs a delay-adjusted
analog stream to tactile transducers — keeping the bass you *feel* in perfect
sync with the audio you *hear*.

Built on the ESP32-S3. Open firmware. Designed for haptic beds, chairs, vests,
and any application where wireless audio needs to drive a wired tactile channel.

## Status
🚧 Under active development. Phase 1 prototype in progress.

## Hardware
- ESP32-S3-WROOM-1 (16MB flash, 8MB PSRAM)
- PCM5102A I2S DAC
- Adafruit STEMMA QT rotary encoder (seesaw)
- SparkFun SerLCD 20x4 RGB

## Features (planned)
- [x] BT A2DP sink (phone → HaptiCaster)
- [x] BT A2DP source (HaptiCaster → headphones)
- [x] Adjustable analog delay (0–400 ms) via rotary encoder
- [ ] Per-headphone latency profiles (auto-recall by MAC)
- [ ] AVRCP passthrough (play/pause/skip from either end)
- [ ] Web configuration UI
- [ ] OTA firmware updates

## License
MIT

## Project
Part of the HaptiCaster product line — [hapticaster.com](https://hapticaster.com)



## Commercial Inquiries
Interested in HaptiCaster for your product? MassiveProfits2u@proton.me
