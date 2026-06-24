
// spectrum_fft.h - Real-time FFT using the arduinoFFT library.

// This is the hardware analog of the Python prototype's spectrum.py:
// same windowing concept (Hann), same one-sided magnitude spectrum
// idea, but using fixed-size static arrays instead of NumPy, since
// the ESP32 doesn't have the memory or runtime to allocate flexibly
// the way a desktop Python script can.

#ifndef SPECTRUM_FFT_H
#define SPECTRUM_FFT_H

#include "config.h"
#include <arduinoFFT.h>

class SpectrumFFT {
public:
	SpectrumFFT();

	// Returns the buffer the caller should fill with the next block of
	// raw audio samples (real part of the FFT input).
	float *getSampleBuffer() { return vReal; }

	// Runs windowing + FFT + magnitude computation on whatever is
	// currently in the sample buffer.
	void computeMagnitudes();

	// Returns the computed one-sided magnitude spectrum, length
	// FFT_SAMPLES/2, in dB.
	float *getMagnitudes() { return magnitudesDb; }

private:
	// arduinoFFT operates in-place on these two arrays: vReal holds the
	// signal (and afterward, the real part of the FFT result); vImag
	// must be zeroed before each transform since our input is
	// real-valued (no imaginary component).
	float vReal[FFT_SAMPLES];
	float vImag[FFT_SAMPLES];
	float magnitudesDb[FFT_SAMPLES / 2];

	ArduinoFFT<float> fft;
};

#endif
