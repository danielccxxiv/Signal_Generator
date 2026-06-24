
# filter_bank.py - FIR bandpass filter bank design.

"""
Splits an audio signal into bass/mid/treble bands using FIR
(Finite Impulse Response) filters, designed via the window method
through scipy.signal.firwin.
"""

from dataclasses import dataclass

import numpy as np
from scipy import signal as sp_signal


@dataclass
class BandFilter:
    name: str
    low_hz: float
    high_hz: float
    taps: np.ndarray  # FIR filter coefficients


def design_filter_bank(fs: float, num_taps: int = 501) -> list[BandFilter]:
    nyquist = fs / 2

    bands = [
        ("bass",    20,    250),
        ("mid",     250,   4000),
        ("treble",  4000,  min(16000, nyquist - 100)),  # stay clear of Nyquist
    ]

    filters = []
    for name, low, high in bands:
        if high >= nyquist:
            raise ValueError(
                f"Band '{name}' upper edge {high} Hz exceeds Nyquist "
                f"frequency {nyquist} Hz for fs={fs} Hz. Increase fs or "
                f"lower the band edges."
            )

        if low == 0:
            # Lowpass case (not used in default bands above, but kept
            # for completeness if someone adds a true "sub-bass" band)
            taps = sp_signal.firwin(num_taps, high, fs=fs, pass_zero=True)
        else:
            # Bandpass: firwin with two cutoffs and pass_zero=False
            taps = sp_signal.firwin(num_taps, [low, high], fs=fs, pass_zero=False)

        filters.append(BandFilter(name=name, low_hz=low, high_hz=high, taps=taps))

    return filters


def apply_filter(signal_in: np.ndarray, band: BandFilter) -> np.ndarray:
    return sp_signal.lfilter(band.taps, [1.0], signal_in)


def band_level_db(filtered_signal: np.ndarray) -> float:
    rms = np.sqrt(np.mean(filtered_signal ** 2))
    return 20 * np.log10(rms + 1e-12)


def theoretical_response(band: BandFilter, fs: float, n_points: int = 2048):
    freqs, response = sp_signal.freqz(band.taps, worN=n_points, fs=fs)
    response_db = 20 * np.log10(np.abs(response) + 1e-12)
    return freqs, response_db
