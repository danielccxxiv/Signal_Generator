
// ESP32 Real-Time Audio Spectrum Analyzer

// Hardware: ESP32 + INMP441 (I2S MEMS microphone) + SSD1306 OLED
// Function: Samples audio via I2S, computes a real-time FFT, and
//           displays a live bar-graph spectrum on the OLED.
//
// This is the hardware port of the Python prototype verified in
// analysis/verify.py (see project README). The Python version proved
// the algorithm against known test signals; this file is the
// real-time, fixed-memory version of the same FFT concept running on
// actual sampled audio.

// Like the bench supply firmware, this file only handles setup/loop
// orchestration - the I2S sampling, FFT, and display logic each live
// in their own module so they can be reasoned about independently.

#include "audio_input.h"
#include "config.h"
#include "spectrum_display.h"
#include "spectrum_fft.h"

AudioInput audioInput;
SpectrumFFT spectrumFFT;
SpectrumDisplay display;

void setup() {
	Serial.begin(115200);
	delay(200);

	Serial.println(F("=== ESP32 Spectrum Analyzer: boot ==="));

	if (!audioInput.begin()) {
		Serial.println(F("FATAL: I2S microphone init failed. Check wiring."));
		while (true) {
			delay(1000);
		}
	}

	if (!display.begin()) {
		Serial.println(F("WARNING: OLED not found. Continuing without display."));
	}

	Serial.println(F("Init complete. Sampling..."));
}

void loop() {
	// Block until a full FFT-sized buffer of fresh samples is ready.
	// This is the real-time constraint: the work below (FFT + display)
	// must finish well within the time it takes to fill the next buffer,
	// or samples get dropped. See spectrum_fft.h for the timing budget.
	if (!audioInput.readBlock(spectrumFFT.getSampleBuffer(), FFT_SAMPLES)) {
		return; // buffer not ready yet, try again next loop iteration
	}

	spectrumFFT.computeMagnitudes();

	if (display.isReady()) {
		display.drawSpectrum(spectrumFFT.getMagnitudes(), FFT_SAMPLES / 2);
	}
}
