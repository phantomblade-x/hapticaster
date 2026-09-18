#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

class PcmAudioPipeline {
public:
    static constexpr uint32_t sample_rate = 48000;
    static constexpr uint32_t max_delay_ms = 400;

    bool begin(uint8_t bclk_pin, uint8_t lrck_pin, uint8_t data_pin);
    void submit_pcm(const int16_t* samples, size_t sample_count);
    void set_delay_ms(uint32_t delay_ms);
    uint32_t delay_ms() const;
    void set_volume_percent(uint8_t volume_percent);
    uint8_t volume_percent() const;
    void set_test_tone(bool enabled);

private:
    static constexpr size_t max_frames = sample_rate * max_delay_ms / 1000;
    static void output_task(void* context);
    void run_output_task();

    int16_t* buffer_ = nullptr;
    size_t write_frame_ = 0;
    size_t available_frames_ = 0;
    uint32_t delay_ms_ = 0;
    uint8_t volume_percent_ = 100;
    bool test_tone_enabled_ = false;
    float test_tone_phase_ = 0.0f;
    portMUX_TYPE lock_ = portMUX_INITIALIZER_UNLOCKED;
};