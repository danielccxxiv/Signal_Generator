
# spectrum.py - FFT-based spectrum analysis.

import numpy as np


def compute_spectrum(signal: np.ndarray, fs: float, window: str = "hann"):
    n = len(signal)

    if window == "hann":
        win = np.hanning(n)
    elif window == "none":
        win = np.ones(n)
    else:
        raise ValueError(f"Unknown window type: {window}")

    windowed = signal * win

    # rfft assumes a real input and only returns the non-negative
    # frequency half of the spectrum - the negative-frequency half is
    # a mirror image for real signals, so it carries no extra info.
    spectrum = np.fft.rfft(windowed)
    freqs = np.fft.rfftfreq(n, d=1 / fs)

    magnitude = np.abs(spectrum)

    # Normalize by window energy so amplitude readings are comparable
    # across different window choices, then convert to dB. A small
    # epsilon avoids log(0) for any exactly-zero bins.
    magnitude = magnitude / (np.sum(win) / 2)
    magnitude_db = 20 * np.log10(magnitude + 1e-12)

    return freqs, magnitude_db


def compute_spectrogram(signal: np.ndarray, fs: float, window_size: int = 1024, overlap: float = 0.5):
    step = int(window_size * (1 - overlap))
    n_windows = (len(signal) - window_size) // step + 1

    freqs = np.fft.rfftfreq(window_size, d=1 / fs)
    spec = np.zeros((len(freqs), n_windows))
    times = np.zeros(n_windows)

    win = np.hanning(window_size)

    for i in range(n_windows):
        start = i * step
        segment = signal[start:start + window_size] * win
        fft_result = np.fft.rfft(segment)
        spec[:, i] = 20 * np.log10(np.abs(fft_result) / (np.sum(win) / 2) + 1e-12)
        times[i] = (start + window_size / 2) / fs  # timestamp at window center

    return times, freqs, spec


def find_peak_frequency(freqs: np.ndarray, magnitude_db: np.ndarray) -> float:
    peak_idx = np.argmax(magnitude_db)
    return freqs[peak_idx]
