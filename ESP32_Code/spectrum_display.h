
// spectrum_display.h - OLED bar-graph spectrum display.

// Groups the FFT's raw frequency bins into a smaller number of bars
// (NUM_DISPLAY_BARS) since a 128px-wide OLED can't legibly show
// FFT_SAMPLES/2 individual bins. Each bar's height represents the
// average magnitude of the bins it covers.

#ifndef SPECTRUM_DISPLAY_H
#define SPECTRUM_DISPLAY_H

#include "config.h"
#include <Adafruit_SSD1306.h>

class SpectrumDisplay {
public:
	bool begin();
	bool isReady() const { return ready; }

	// magnitudesDb: array of length numBins (in dB).
	void drawSpectrum(const float *magnitudesDb, uint16_t numBins);

private:
	Adafruit_SSD1306 oled{OLED_WIDTH, OLED_HEIGHT, &Wire, -1};
	bool ready = false;
};

#endif
