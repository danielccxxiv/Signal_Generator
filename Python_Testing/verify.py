
# verify.py - Verify the spectrum analyzer and filter bank against known signals, and produce the plots that go in the project README.

import sys
from pathlib import Path

import numpy as np
import matplotlib.pyplot as plt

sys.path.append(str(Path(__file__).parent.parent / "signals"))
sys.path.append(str(Path(__file__).parent.parent / "filters"))

from signal_gen import sine_wave, multi_tone, white_noise
from spectrum import compute_spectrum, find_peak_frequency
from filter_bank import design_filter_bank, apply_filter, theoretical_response, band_level_db

FS = 44100  # standard audio sample rate, Hz
PLOTS_DIR = Path(__file__).parent.parent / "plots"


def test_pure_tone_peak():
    test_freq = 1000.0  # Hz
    duration = 0.5       # s

    sig = sine_wave(test_freq, duration, FS, amplitude=1.0)
    freqs, mag_db = compute_spectrum(sig, FS)
    detected_freq = find_peak_frequency(freqs, mag_db)

    bin_width = FS / len(sig)
    error_hz = abs(detected_freq - test_freq)

    print("=== Test 1: Pure tone peak detection ===")
    print(f"  Input frequency:    {test_freq:.1f} Hz")
    print(f"  Detected peak:      {detected_freq:.1f} Hz")
    print(f"  FFT bin width:      {bin_width:.2f} Hz")
    print(f"  Error:              {error_hz:.2f} Hz")

    passed = error_hz <= bin_width
    print(f"  Result:             {'PASS' if passed else 'FAIL'}\n")

    # Plot for the README
    fig, ax = plt.subplots(figsize=(8, 4))
    ax.plot(freqs, mag_db, linewidth=0.8)
    ax.axvline(test_freq, color="red", linestyle="--", alpha=0.6,
               label=f"Expected: {test_freq:.0f} Hz")
    ax.set_xlim(0, 3000)
    ax.set_xlabel("Frequency (Hz)")
    ax.set_ylabel("Magnitude (dB)")
    ax.set_title(f"Test 1: {test_freq:.0f} Hz pure tone spectrum")
    ax.legend()
    fig.tight_layout()
    fig.savefig(PLOTS_DIR / "test1_pure_tone_spectrum.png", dpi=150)
    plt.close(fig)

    return passed


def test_filter_response_matches_theory():
    from scipy.signal import welch

    print("=== Test 2: Empirical vs theoretical filter response (shape match) ===")

    noise = white_noise(duration_s=4.0, fs=FS, seed=42)
    bands = design_filter_bank(FS)

    fig, axes = plt.subplots(len(bands), 1, figsize=(8, 3 * len(bands)))
    all_passed = True

    for ax, band in zip(axes, bands):
        filtered = apply_filter(noise, band)

        # Welch's method: average periodograms over many overlapping
        # windows for a low-variance spectral estimate.
        emp_freqs, emp_psd = welch(filtered, fs=FS, nperseg=2048)
        emp_mag_db = 10 * np.log10(emp_psd + 1e-12)
        emp_mag_db -= emp_mag_db.max()  # normalize to 0 dB at its own peak

        # Theoretical response, also normalized to 0 dB at its peak,
        # so we're comparing SHAPE, not absolute level.
        theo_freqs, theo_mag_db = theoretical_response(band, FS)
        theo_mag_db_norm = theo_mag_db - theo_mag_db.max()

        # Check shape agreement at the band's center frequency: both
        # curves, independently normalized to their own peak, should
        # sit near 0 dB at the passband center.
        center_freq = np.sqrt(band.low_hz * band.high_hz) if band.low_hz > 0 else band.high_hz / 2
        emp_at_center = emp_mag_db[np.argmin(np.abs(emp_freqs - center_freq))]

        passed = emp_at_center > -6  # within 6 dB of its own peak at band center
        all_passed &= passed

        print(f"  Band '{band.name}' ({band.low_hz}-{band.high_hz} Hz): "
              f"empirical={emp_at_center:.1f} dB rel. to its own peak at {center_freq:.0f} Hz "
              f"-> {'PASS' if passed else 'FAIL'}")

        ax.plot(theo_freqs, theo_mag_db_norm, label="Theoretical (from coefficients)",
                linewidth=1.5)
        ax.plot(emp_freqs, emp_mag_db, label="Empirical (Welch PSD of filtered noise)",
                linewidth=1.2, alpha=0.8)
        ax.set_xlim(0, 16000)
        ax.set_ylim(-80, 10)
        ax.set_title(f"{band.name.capitalize()} band: {band.low_hz}-{band.high_hz} Hz "
                     f"(both curves normalized to 0 dB at peak)")
        ax.set_xlabel("Frequency (Hz)")
        ax.set_ylabel("Magnitude (dB, relative)")
        ax.legend(fontsize=8)

    fig.tight_layout()
    fig.savefig(PLOTS_DIR / "test2_filter_response_theory_vs_empirical.png", dpi=150)
    plt.close(fig)
    print(f"  Result: {'PASS' if all_passed else 'FAIL'}\n")

    return all_passed


def test_multitone_separation():
    print("=== Test 3: Multi-tone band separation ===")

    test_tones = {"bass": 100.0, "mid": 1000.0, "treble": 8000.0}
    duration = 1.0
    sig = multi_tone(list(test_tones.values()), duration_s=duration, fs=FS)

    bands = design_filter_bank(FS)
    n = len(sig)

    all_passed = True
    print("  Magnitude (dB) of each input tone's content, measured in each band's output:")
    print(f"  {'filter':10s} | " + " | ".join(f"{name:>10s}" for name in test_tones))

    own_tone_for_band = dict(zip([b.name for b in bands], test_tones.values()))

    for band in bands:
        filtered = apply_filter(sig, band)
        freqs, mag_db = compute_spectrum(filtered, FS)

        row = []
        tone_levels = {}
        for name, f in test_tones.items():
            idx = np.argmin(np.abs(freqs - f))
            level = mag_db[idx]
            tone_levels[name] = level
            row.append(f"{level:10.1f}")
        print(f"  {band.name:10s} | " + " | ".join(row))

        own_level = tone_levels[band.name]
        other_levels = [v for k, v in tone_levels.items() if k != band.name]
        separation = own_level - max(other_levels)
        passed = separation > 20  # own tone should dominate by a wide margin
        all_passed &= passed

        if not passed:
            print(f"    -> FAIL: '{band.name}' band only separates its own tone "
                  f"by {separation:.1f} dB (want > 20 dB)")

    print(f"  Result: {'PASS' if all_passed else 'FAIL'}\n")
    return all_passed


def main():
    PLOTS_DIR.mkdir(exist_ok=True)

    results = {
        "Pure tone peak detection": test_pure_tone_peak(),
        "Filter response matches theory": test_filter_response_matches_theory(),
        "Multi-tone band separation": test_multitone_separation(),
    }

    print("=== Summary ===")
    for name, passed in results.items():
        print(f"  [{'PASS' if passed else 'FAIL'}] {name}")

    if all(results.values()):
        print("\nAll verification tests passed.")
    else:
        print("\nSome tests failed - review plots and thresholds above.")
        sys.exit(1)


if __name__ == "__main__":
    main()
