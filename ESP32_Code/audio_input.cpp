#include "audio_input.h"

bool AudioInput::begin() {
	i2s_config_t i2sConfig = {.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX),
							  .sample_rate = SAMPLE_RATE_HZ,
							  .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
							  // INMP441 transmits its 24-bit sample left-justified in a 32-bit
							  // slot, on one channel only. We wire L/R to GND so it transmits
							  // on the left channel - see config.h wiring note.
							  .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
							  .communication_format = i2s_comm_format_t(I2S_COMM_FORMAT_STAND_I2S),
							  .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
							  .dma_buf_count = 4,
							  .dma_buf_len = FFT_SAMPLES,
							  .use_apll = false,
							  .tx_desc_auto_clear = false,
							  .fixed_mclk = 0};

	i2s_pin_config_t pinConfig = {.bck_io_num = I2S_SCK_PIN,
								  .ws_io_num = I2S_WS_PIN,
								  .data_out_num = I2S_PIN_NO_CHANGE,
								  .data_in_num = I2S_SD_PIN};

	esp_err_t err = i2s_driver_install(I2S_PORT, &i2sConfig, 0, nullptr);
	if (err != ESP_OK) {
		Serial.print(F("i2s_driver_install failed: "));
		Serial.println(err);
		return false;
	}

	err = i2s_set_pin(I2S_PORT, &pinConfig);
	if (err != ESP_OK) {
		Serial.print(F("i2s_set_pin failed: "));
		Serial.println(err);
		return false;
	}

	initialized = true;
	return true;
}

bool AudioInput::readBlock(float *sampleBuffer, size_t count) {
	if (!initialized) {
		return false;
	}

	// Read raw 32-bit I2S words into a temporary stack buffer, then
	// convert to float. A static buffer avoids repeated stack
	// allocation on every call - this function runs every loop iteration.
	static int32_t rawBuffer[FFT_SAMPLES];

	size_t bytesRead = 0;
	esp_err_t err =
		i2s_read(I2S_PORT, rawBuffer, count * sizeof(int32_t), &bytesRead, pdMS_TO_TICKS(100));

	if (err != ESP_OK || bytesRead != count * sizeof(int32_t)) {
		return false; // partial or failed read - caller will retry next loop
	}

	for (size_t i = 0; i < count; i++) {
		// INMP441 data sits in the upper bits of the 32-bit word (it's a
		// 24-bit sample, left-justified). Shift right to recover it, then
		// normalize to roughly [-1.0, 1.0] using the 24-bit full-scale range.
		int32_t sample24 = rawBuffer[i] >> 8;
		sampleBuffer[i] = sample24 / 8388608.0f; // 2^23
	}

	return true;
}
