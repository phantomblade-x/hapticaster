#include <Arduino.h>
#include <BLE2902.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <math.h>

#include "PcmAudioPipeline.h"

namespace {
constexpr char service_uuid[] = "7f2e0001-6b3a-4f9a-9d3d-6f8b8d7a0001";
constexpr char command_uuid[] = "7f2e0002-6b3a-4f9a-9d3d-6f8b8d7a0001";
constexpr char status_uuid[] = "7f2e0003-6b3a-4f9a-9d3d-6f8b8d7a0001";

BLECharacteristic* status_characteristic = nullptr;
PcmAudioPipeline audio_pipeline;
bool tone_enabled = false;
float tone_phase = 0.0f;
bool audio_pipeline_ready = false;

class CommandCallbacks final : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* characteristic) override {
        std::string command = characteristic->getValue();
        Serial.printf("BLE write received, length=%u\n", static_cast<unsigned>(command.length()));
        if (status_characteristic != nullptr) {
            status_characteristic->setValue("write received");
            status_characteristic->notify();
        }

        if (command.empty()) {
            return;
        }

        Serial.printf("BLE command: %s\n", command.c_str());
        if (command.rfind("delay=", 0) == 0) {
            audio_pipeline.set_delay_ms(static_cast<uint32_t>(atoi(command.c_str() + 6)));
        }
        if (command.rfind("volume=", 0) == 0) {
            audio_pipeline.set_volume_percent(static_cast<uint8_t>(atoi(command.c_str() + 7)));
        }
        if (command == "tone=on") {
            tone_enabled = true;
            audio_pipeline.set_test_tone(true);
        } else if (command == "tone=off") {
            tone_enabled = false;
            audio_pipeline.set_test_tone(false);
        }
        if (status_characteristic != nullptr) {
            String status = "delay=" + String(audio_pipeline.delay_ms()) +
                            "ms volume=" + String(audio_pipeline.volume_percent()) +
                            "% tone=" + (tone_enabled ? "on" : "off");
            status_characteristic->setValue(status.c_str());
            status_characteristic->notify();
        }
    }
};
}

void setup() {
    Serial.begin(115200);

#ifdef LED_BUILTIN
    pinMode(LED_BUILTIN, OUTPUT);
    digitalWrite(LED_BUILTIN, LOW);
#endif

    audio_pipeline_ready = audio_pipeline.begin(14, 15, 16);
    if (!audio_pipeline_ready) {
        Serial.println("PCM5102A I2S initialization failed");
    } else {
        Serial.println("PCM5102A I2S output ready");
    }

    BLEDevice::init("HaptiCaster_Proto");
    BLEServer* server = BLEDevice::createServer();
    BLEService* service = server->createService(service_uuid);

    BLECharacteristic* command_characteristic = service->createCharacteristic(
        command_uuid,
        BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
    command_characteristic->setCallbacks(new CommandCallbacks());

    status_characteristic = service->createCharacteristic(
        status_uuid,
        BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
    status_characteristic->addDescriptor(new BLE2902());
    status_characteristic->setValue("ready");

    service->start();
    BLEAdvertising* advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(service_uuid);
    BLEAdvertisementData scan_response;
    scan_response.setName("HaptiCaster_Proto");
    advertising->setScanResponseData(scan_response);
    advertising->setScanResponse(true);
    BLEDevice::startAdvertising();
    Serial.println("BLE control service and PCM pipeline ready");
}

void loop() {
    static uint32_t last_report = 0;
    if (millis() - last_report >= 5000) {
        last_report = millis();
        Serial.printf("HaptiCaster alive; I2S=%s; delay=%ums\n",
                  audio_pipeline_ready ? "ready" : "failed",
                  audio_pipeline.delay_ms());
    }
#ifdef LED_BUILTIN
    static uint32_t last_led_toggle = 0;
    if (millis() - last_led_toggle >= 500) {
        last_led_toggle = millis();
        digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
#endif
    delay(10);
}
