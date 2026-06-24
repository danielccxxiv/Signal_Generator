
# chirp_spectrogram_demo.py - Generate a spectrogram of a linear chirp.

import sys
from pathlib import Path

import matplotlib.pyplot as plt

sys.path.append(str(Path(__file__).parent.parent / "signals"))
from signal_gen import chirp
from spectrum import compute_spectrogram

FS = 44100
PLOTS_DIR = Path(__file__).parent.parent / "plots"


def main():
    PLOTS_DIR.mkdir(exist_ok=True)

    f0, f1 = 200, 8000
    sig = chirp(f0, f1, duration_s=2.0, fs=FS)
    times, freqs, spec = compute_spectrogram(sig, FS, window_size=1024, overlap=0.75)

    fig, ax = plt.subplots(figsize=(8, 4.5))
    mesh = ax.pcolormesh(times, freqs, spec, shading="auto", vmin=-80, vmax=0, cmap="magma")
    ax.set_ylim(0, f1 + 1000)
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Frequency (Hz)")
    ax.set_title(f"Spectrogram of a {f0} Hz -> {f1} Hz linear chirp")
    fig.colorbar(mesh, ax=ax, label="Magnitude (dB)")
    fig.tight_layout()

    out_path = PLOTS_DIR / "chirp_spectrogram.png"
    fig.savefig(out_path, dpi=150)
    print(f"Saved: {out_path}")
    print(f"Expected: a single clean diagonal line from {f0} Hz to {f1} Hz "
          f"over 2.0 seconds. A curved or fragmented line indicates a bug "
          f"in the spectrogram's time/frequency axis calculation.")


if __name__ == "__main__":
    main()
