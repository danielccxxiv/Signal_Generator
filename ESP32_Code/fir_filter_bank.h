
// fir_filter_bank.h - Real-time per-sample FIR filtering for the
// bass/mid/treble bands, using a circular buffer convolution.

#ifndef FIR_FILTER_BANK_H
#define FIR_FILTER_BANK_H

#include "fir_coefficients.h"
#include <Arduino.h>

enum class FilterBand : uint8_t { BASS = 0, MID = 1, TREBLE = 2, NUM_BANDS = 3 };

class FirFilterBank {
public:
	FirFilterBank();

	// Resets all history buffers to zero - call once at startup, and
	// optionally if you ever want to clear filter "memory" (e.g. after
	// a long silence) rather than let old samples decay out naturally.
	void reset();

	// Pushes one new raw audio sample through all three band filters.
	// Call once per incoming sample (e.g. from within the I2S read
	// loop). After calling, use getBandOutput() to read each band's
	// filtered value for that same sample.
	void processSample(float rawSample);

	// Returns the most recently computed filtered output for the given
	// band, corresponding to the last processSample() call.
	float getBandOutput(FilterBand band) const { return lastOutput[static_cast<uint8_t>(band)]; }

	// Convenience: running RMS level (in dB) for a band, updated
	// incrementally as samples arrive - this is what would drive a
	// per-band VU-meter-style display, the embedded equivalent of the
	// Python prototype's band_level_db().
	float getBandLevelDb(FilterBand band) const;

private:
	static constexpr uint8_t NUM_BANDS = 3;

	// Circular history buffer, shared across all three bands since
	// they all filter the SAME incoming raw signal - only the
	// coefficients differ per band, not the input history.
	float history[FIR_NUM_TAPS] = {0};
	uint16_t writeIndex = 0;

	float lastOutput[NUM_BANDS] = {0, 0, 0};

	// Running mean-square per band, updated with an exponential moving
	// average rather than a fixed window - avoids needing to store a
	// separate buffer of past squared samples just for level metering.
	float runningMeanSquare[NUM_BANDS] = {0, 0, 0};
	static constexpr float LEVEL_EMA_ALPHA = 0.001f; // smoothing factor, see .cpp for tuning notes

	const float *tapsForBand(uint8_t bandIndex) const;
	float convolveBand(const float *taps) const;
};

#endif
