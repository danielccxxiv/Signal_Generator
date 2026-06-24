
// mic_validation.ino - Standalone INMP441 wiring/gain check.

#include <driver/i2s.h>

// Must match config.h in the main firmware - kept independent here
// so this sketch has zero dependency on the rest of the project and
// can be flashed completely standalone.
#define I2S_WS_PIN 25
#define I2S_SCK_PIN 26
#define I2S_SD_PIN 22
#define SAMPLE_RATE_HZ 44100

constexpr i2s_port_t I2S_PORT = I2S_NUM_0;
constexpr int BLOCK_SIZE = 256; // small block, just for live plotting

// If your mic's data sits in a different bit position than the
// INMP441's documented 24-bit-left-justified-in-32-bit-slot format,
// try changing this shift amount (common alternates: 11, 14).
constexpr int BIT_SHIFT = 8;

void setup() {
	Serial.begin(115200);
	delay(500);

	i2s_config_t i2sConfig = {.mode = i2s_mode_t(I2S_MODE_MASTER | I2S_MODE_RX),
							  .sample_rate = SAMPLE_RATE_HZ,
							  .bits_per_sample = I2S_BITS_PER_SAMPLE_32BIT,
							  .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,
							  .communication_format = i2s_comm_format_t(I2S_COMM_FORMAT_STAND_I2S),
							  .intr_alloc_flags = ESP_INTR_FLAG_LEVEL1,
							  .dma_buf_count = 4,
							  .dma_buf_len = BLOCK_SIZE,
							  .use_apll = false,
							  .tx_desc_auto_clear = false,
							  .fixed_mclk = 0};

	i2s_pin_config_t pinConfig = {.bck_io_num = I2S_SCK_PIN,
								  .ws_io_num = I2S_WS_PIN,
								  .data_out_num = I2S_PIN_NO_CHANGE,
								  .data_in_num = I2S_SD_PIN};

	esp_err_t err = i2s_driver_install(I2S_PORT, &i2sConfig, 0, nullptr);
	if (err != ESP_OK) {
		Serial.print("FATAL: i2s_driver_install failed, code ");
		Serial.println(err);
		while (true)
			delay(1000);
	}

	err = i2s_set_pin(I2S_PORT, &pinConfig);
	if (err != ESP_OK) {
		Serial.print("FATAL: i2s_set_pin failed, code ");
		Serial.println(err);
		while (true)
			delay(1000);
	}

	Serial.println("=== Mic validation ready ===");
	Serial.println("Open Tools > Serial Plotter now (not Serial Monitor).");
	delay(1000);
}

void loop() {
	static int32_t rawBuffer[BLOCK_SIZE];
	size_t bytesRead = 0;

	esp_err_t err =
		i2s_read(I2S_PORT, rawBuffer, sizeof(rawBuffer), &bytesRead, pdMS_TO_TICKS(100));

	if (err != ESP_OK || bytesRead == 0) {
		return; // nothing to plot this iteration
	}

	size_t samplesRead = bytesRead / sizeof(int32_t);

	// Track min/max over this block to flag clipping in real time,
	// printed periodically rather than every sample (too noisy to read).
	static float blockMin = 1.0f, blockMax = -1.0f;
	static uint32_t lastStatsPrint = 0;

	for (size_t i = 0; i < samplesRead; i++) {
		int32_t sample24 = rawBuffer[i] >> BIT_SHIFT;
		float normalized = sample24 / 8388608.0f; // 2^23

		// Serial Plotter graphs whatever you println() - one value per line.
		Serial.println(normalized, 5);

		if (normalized < blockMin)
			blockMin = normalized;
		if (normalized > blockMax)
			blockMax = normalized;
	}

	// Every ~1 second, print a min/max summary as a comment-style line.
	// Serial Plotter ignores lines it can't parse as numbers, so this
	// is safe to interleave without breaking the live graph - but if
	// you'd rather not see it mixed in, comment this block out.
	if (millis() - lastStatsPrint > 1000) {
		if (blockMax >= 0.99f || blockMin <= -0.99f) {
			Serial.println("# WARNING: clipping detected (value pinned near +-1.0)");
		}
		blockMin = 1.0f;
		blockMax = -1.0f;
		lastStatsPrint = millis();
	}
}
