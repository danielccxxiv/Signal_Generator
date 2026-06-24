
#include "fir_filter_bank.h"

FirFilterBank::FirFilterBank() { reset(); }

void FirFilterBank::reset() {
	for (uint16_t i = 0; i < FIR_NUM_TAPS; i++) {
		history[i] = 0.0f;
	}
	writeIndex = 0;
	for (uint8_t b = 0; b < NUM_BANDS; b++) {
		lastOutput[b] = 0.0f;
		runningMeanSquare[b] = 0.0f;
	}
}

const float *FirFilterBank::tapsForBand(uint8_t bandIndex) const {
	switch (bandIndex) {
	case 0:
		return BASS_TAPS;
	case 1:
		return MID_TAPS;
	default:
		return TREBLE_TAPS;
	}
}

float FirFilterBank::convolveBand(const float *taps) const {
	// Walks backward through the circular history buffer starting at
	// the just-written newest sample. taps[0] multiplies the newest
	// sample, taps[FIR_NUM_TAPS-1] multiplies the oldest - this exact
	// ordering was verified against scipy.signal.lfilter in Python
	// before being translated here (see project notes / commit history
	// for that verification). Getting this backward would silently
	// produce a time-reversed filter, which for a SYMMETRIC linear-phase
	// FIR design (true for all three of our bands) would happen to
	// still work - which is exactly why this needed an explicit
	// numerical check rather than "it compiles and looks plausible."
	float acc = 0.0f;
	uint16_t idx = writeIndex;
	for (uint16_t k = 0; k < FIR_NUM_TAPS; k++) {
		acc += taps[k] * history[idx];
		idx = (idx == 0) ? (FIR_NUM_TAPS - 1) : (idx - 1);
	}
	return acc;
}

void FirFilterBank::processSample(float rawSample) {
	history[writeIndex] = rawSample;

	lastOutput[0] = convolveBand(tapsForBand(0)); // bass
	lastOutput[1] = convolveBand(tapsForBand(1)); // mid
	lastOutput[2] = convolveBand(tapsForBand(2)); // treble

	// Exponential moving average of each band's squared output, for
	// RMS-based level metering without storing a separate sample
	// history per band. alpha=0.001 means the EMA's effective averaging
	// window is roughly 1/alpha = 1000 samples (~23ms at 44.1kHz) - fast
	// enough to track real level changes, slow enough not to flicker
	// sample-to-sample. This is a planning estimate; tune by ear/eye if
	// the meter feels too twitchy or too sluggish once running.
	for (uint8_t b = 0; b < NUM_BANDS; b++) {
		float squared = lastOutput[b] * lastOutput[b];
		runningMeanSquare[b] += LEVEL_EMA_ALPHA * (squared - runningMeanSquare[b]);
	}

	writeIndex = (writeIndex + 1) % FIR_NUM_TAPS;
}

float FirFilterBank::getBandLevelDb(FilterBand band) const {
	uint8_t idx = static_cast<uint8_t>(band);
	float rms = sqrtf(runningMeanSquare[idx]);
	return 20.0f * log10f(rms + 1e-9f);
}
