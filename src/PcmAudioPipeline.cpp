#include "PcmAudioPipeline.h"

#include <esp_heap_caps.h>
#include <driver/i2s.h>
#include <math.h>

namespace {
constexpr i2s_port_t i2s_port = I2S_NUM_0;
constexpr size_t output_frames = 256;
}

bool PcmAudioPipeline::begin(uint8_t bclk_pin, uint8_t lrck_pin, uint8_t data_pin) {
    buffer_ = static_cast<int16_t*>(heap_caps_malloc(
        max_frames * 2 * sizeof(int16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (buffer_ == nullptr) {
        buffer_ = static_cast<int16_t*>(heap_caps_malloc(
            max_frames * 2 * sizeof(int16_t), MALLOC_CAP_8BIT));
    }
    if (buffer_ == nullptr) {
        return false;
    }

    const i2s_config_t config = {
        .mode = static_cast<i2s_mode_t>(I2S_MODE_MASTER | I2S_MODE_TX),
        .sample_rate = sample_rate,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT,
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
        .dma_buf_count = 8,
        .dma_buf_len = output_frames,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0,
    };
    const i2s_pin_config_t pins = {
        .bck_io_num = static_cast<int>(bclk_pin),
        .ws_io_num = static_cast<int>(lrck_pin),
        .data_out_num = static_cast<int>(data_pin),
        .data_in_num = I2S_PIN_NO_CHANGE,
    };

    if (i2s_driver_install(i2s_port, &config, 0, nullptr) != ESP_OK ||
        i2s_set_pin(i2s_port, &pins) != ESP_OK) {
        heap_caps_free(buffer_);
        buffer_ = nullptr;
        return false;
    }

    return xTaskCreatePinnedToCore(
               output_task, "pcm_output", 4096, this, 4, nullptr, 1) == pdPASS;
}

void PcmAudioPipeline::submit_pcm(const int16_t* samples, size_t sample_count) {
    if (buffer_ == nullptr || samples == nullptr) {
        return;
    }

    const size_t frame_count = sample_count / 2;
    portENTER_CRITICAL(&lock_);
    for (size_t frame = 0; frame < frame_count; ++frame) {
        const size_t index = write_frame_ * 2;
        buffer_[index] = samples[frame * 2];
        buffer_[index + 1] = samples[frame * 2 + 1];
        write_frame_ = (write_frame_ + 1) % max_frames;
        if (available_frames_ < max_frames) {
            ++available_frames_;
        }
    }
    portEXIT_CRITICAL(&lock_);
}

void PcmAudioPipeline::set_delay_ms(uint32_t delay_ms) {
    delay_ms_ = min(delay_ms, max_delay_ms);
}

uint32_t PcmAudioPipeline::delay_ms() const {
    return delay_ms_;
}

void PcmAudioPipeline::set_volume_percent(uint8_t volume_percent) {
    volume_percent_ = min(volume_percent, static_cast<uint8_t>(100));
}

uint8_t PcmAudioPipeline::volume_percent() const {
    return volume_percent_;
}

void PcmAudioPipeline::set_test_tone(bool enabled) {
    test_tone_enabled_ = enabled;
}

void PcmAudioPipeline::output_task(void* context) {
    static_cast<PcmAudioPipeline*>(context)->run_output_task();
}

void PcmAudioPipeline::run_output_task() {
    int16_t output[output_frames * 2] = {};
    while (true) {
        if (test_tone_enabled_) {
            constexpr float frequency = 1000.0f;
            constexpr float amplitude = 0.15f * 32767.0f;
            for (size_t frame = 0; frame < output_frames; ++frame) {
                const int16_t sample = static_cast<int16_t>(
                    sinf(test_tone_phase_) * amplitude * volume_percent_ / 100);
                output[frame * 2] = sample;
                output[frame * 2 + 1] = sample;
                test_tone_phase_ += 2.0f * PI * frequency / sample_rate;
                if (test_tone_phase_ >= 2.0f * PI) {
                    test_tone_phase_ -= 2.0f * PI;
                }
            }
            size_t written = 0;
            i2s_write(i2s_port, output, sizeof(output), &written, portMAX_DELAY);
            continue;
        }

        const size_t delay_frames = delay_ms_ * sample_rate / 1000;
        portENTER_CRITICAL(&lock_);
        const size_t playable_frames = available_frames_ > delay_frames
            ? available_frames_ - delay_frames
            : 0;
        const size_t frames_to_write = min(playable_frames, output_frames);
        const size_t oldest_frame = (write_frame_ + max_frames - available_frames_) % max_frames;
        for (size_t frame = 0; frame < frames_to_write; ++frame) {
            const size_t index = ((oldest_frame + frame) % max_frames) * 2;
            output[frame * 2] = static_cast<int16_t>(
                static_cast<int32_t>(buffer_[index]) * volume_percent_ / 100);
            output[frame * 2 + 1] = static_cast<int16_t>(
                static_cast<int32_t>(buffer_[index + 1]) * volume_percent_ / 100);
        }
        available_frames_ -= frames_to_write;
        portEXIT_CRITICAL(&lock_);

        if (frames_to_write == 0) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }

        const size_t bytes = frames_to_write * 2 * sizeof(int16_t);
        size_t written = 0;
        i2s_write(i2s_port, output, bytes, &written, portMAX_DELAY);
        memset(output, 0, sizeof(output));
    }
}