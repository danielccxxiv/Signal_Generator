
# signal_gen.py - Generate known test signals for verifying the spectrumanalyzer and filter bank.

import numpy as np

def sine_wave(freq_hz: float, duration_s: float, fs: float,
              amplitude: float = 1.0, phase_rad: float = 0.0) -> np.ndarray:
    """A single pure tone. The simplest possible test case - the FFT
    of this should show one peak at freq_hz and (ideally) nothing else."""
    t = np.arange(0, duration_s, 1 / fs)
    return amplitude * np.sin(2 * np.pi * freq_hz * t + phase_rad)


def multi_tone(freqs_hz: list[float], duration_s: float, fs: float,
               amplitudes: list[float] | None = None) -> np.ndarray:
    """Sum of several pure tones - useful for testing whether the
    filter bank correctly separates bands that contain known content."""
    if amplitudes is None:
        amplitudes = [1.0] * len(freqs_hz)
    if len(amplitudes) != len(freqs_hz):
        raise ValueError("freqs_hz and amplitudes must be the same length")

    t = np.arange(0, duration_s, 1 / fs)
    signal = np.zeros_like(t)
    for f, a in zip(freqs_hz, amplitudes):
        signal += a * np.sin(2 * np.pi * f * t)
    return signal


def white_noise(duration_s: float, fs: float, amplitude: float = 1.0,
                 seed: int | None = None) -> np.ndarray:
    """Flat-spectrum noise - useful for checking a filter's frequency
    response empirically, since a perfect filter applied to white
    noise should reveal the filter's own shape in the output spectrum."""
    rng = np.random.default_rng(seed)
    n_samples = int(duration_s * fs)
    return amplitude * rng.standard_normal(n_samples)


def chirp(f0_hz: float, f1_hz: float, duration_s: float, fs: float) -> np.ndarray:
    """A linearly swept-frequency tone, from f0_hz to f1_hz over the
    signal duration. Good for visually confirming a spectrogram's time
    axis and frequency axis are both correct - a chirp should show up
    as a clean diagonal line."""
    t = np.arange(0, duration_s, 1 / fs)
    k = (f1_hz - f0_hz) / duration_s  # sweep rate, Hz/s
    phase = 2 * np.pi * (f0_hz * t + 0.5 * k * t ** 2)
    return np.sin(phase)
