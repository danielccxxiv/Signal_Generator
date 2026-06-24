
#include "spectrum_fft.h"

SpectrumFFT::SpectrumFFT() : fft(vReal, vImag, FFT_SAMPLES, SAMPLE_RATE_HZ) {}

void SpectrumFFT::computeMagnitudes() {
	// Imaginary part must be zeroed every call - arduinoFFT overwrites
	// it during the transform, and stale values here would corrupt the
	// next computation (this exact gotcha shows up in several of the
	// ESP32 FFT examples in the wild, called out explicitly because
	// it's an easy thing to forget when refactoring this loop later).
	for (uint16_t i = 0; i < FFT_SAMPLES; i++) {
		vImag[i] = 0.0f;
	}

	// Hann window - same choice and same reasoning as the Python
	// prototype's compute_spectrum: trades main-peak width for much
	// lower spectral leakage into neighboring bins.
	fft.windowing(vReal, FFT_SAMPLES, FFTWindow::Hann, FFTDirection::Forward);

	fft.compute(vReal, vImag, FFT_SAMPLES, FFTDirection::Forward);

	// Converts the complex vReal/vImag pair into magnitudes, written
	// back into vReal. Only the first FFT_SAMPLES/2 entries are
	// meaningful for a real-valued input signal (one-sided spectrum) -
	// same reasoning as numpy.fft.rfft in the Python version.
	fft.complexToMagnitude(vReal, vImag, FFT_SAMPLES);

	for (uint16_t i = 0; i < FFT_SAMPLES / 2; i++) {
		// Small epsilon avoids log10(0) on a silent input, matching the
		// Python prototype's epsilon handling in compute_spectrum.
		magnitudesDb[i] = 20.0f * log10f(vReal[i] + 1e-6f);
	}
}
