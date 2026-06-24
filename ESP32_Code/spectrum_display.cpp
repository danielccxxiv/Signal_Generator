
#include "spectrum_display.h"

bool SpectrumDisplay::begin() {
	if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDR)) {
		ready = false;
		return false;
	}
	oled.clearDisplay();
	oled.display();
	ready = true;
	return true;
}

void SpectrumDisplay::drawSpectrum(const float *magnitudesDb, uint16_t numBins) {
	oled.clearDisplay();

	// Skip bin 0 (DC offset) - it carries no audio frequency content
	// and would otherwise show up as a misleadingly tall first bar,
	// the same reasoning that led the Python prototype to start its
	// frequency axis above 0 Hz in the FFT bin-width discussion.
	const uint16_t firstBin = 1;
	const uint16_t usableBins = numBins - firstBin;
	const uint16_t binsPerBar = usableBins / NUM_DISPLAY_BARS;

	// Integer division above truncates - e.g. 255 usable bins over 32
	// bars gives 7 bins/bar with a remainder of 31 bins. Without
	// accounting for that remainder, the last several hundred Hz of
	// spectrum (the highest frequencies) would silently never be drawn.
	// Folding the remainder into the final bar's range keeps the full
	// measured spectrum on screen, at the cost of the last bar covering
	// a slightly wider frequency range than the others.
	const uint16_t lastBarExtra = usableBins - (binsPerBar * NUM_DISPLAY_BARS);

	const int barWidth = OLED_WIDTH / NUM_DISPLAY_BARS;

	for (uint16_t bar = 0; bar < NUM_DISPLAY_BARS; bar++) {
		uint16_t binStart = firstBin + bar * binsPerBar;
		uint16_t binEnd = binStart + binsPerBar;
		if (bar == NUM_DISPLAY_BARS - 1) {
			binEnd += lastBarExtra;
		}

		// Average the magnitude across this bar's bins, rather than
		// taking a single bin's value or their peak - averaging gives a
		// steadier-looking display; peak-holding would make the bars
		// flicker more on noisy/transient audio.
		float sum = 0.0f;
		uint16_t binCount = 0;
		for (uint16_t b = binStart; b < binEnd && b < numBins; b++) {
			sum += magnitudesDb[b];
			binCount++;
		}
		float avgDb = (binCount > 0) ? (sum / binCount) : DISPLAY_MIN_DB;

		// Map dB range to pixel height, clamped to the display bounds.
		float normalized = (avgDb - DISPLAY_MIN_DB) / (DISPLAY_MAX_DB - DISPLAY_MIN_DB);
		normalized = constrain(normalized, 0.0f, 1.0f);
		int barHeight = (int)(normalized * OLED_HEIGHT);

		int x = bar * barWidth;
		int y = OLED_HEIGHT - barHeight;
		oled.fillRect(x, y, barWidth - 1, barHeight, SSD1306_WHITE);
	}

	oled.display();
}
