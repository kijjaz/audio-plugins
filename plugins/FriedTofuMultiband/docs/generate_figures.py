#!/usr/bin/env python3
"""Generate publication-grade vector PDF figures for Fried Tofu Multiband v1.1.0 whitepaper."""
import math
from pathlib import Path
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

FIG_DIR = Path(__file__).resolve().parent / "figures"
FIG_DIR.mkdir(parents=True, exist_ok=True)

plt.rcParams.update({
    "font.family": "serif",
    "font.size": 9.0,
    "axes.titlesize": 10.0,
    "axes.titleweight": "bold",
    "axes.labelsize": 9.0,
    "legend.fontsize": 7.8,
    "figure.dpi": 180,
})

def design_lp(num_taps, fc_hz, fs):
    fc = fc_hz / fs
    M = num_taps - 1
    mid = M // 2
    n = np.arange(num_taps)
    d = n - mid
    sinc = np.where(d == 0, 2.0 * fc, np.sin(2.0 * np.pi * fc * d) / (np.pi * d))
    r = n / M
    w = 0.35875 - 0.48829 * np.cos(2.0 * np.pi * r) + 0.14128 * np.cos(4.0 * np.pi * r) - 0.01168 * np.cos(6.0 * np.pi * r)
    h = sinc * w
    return h / np.sum(h)

def fir_freq_resp(h, freqs, fs):
    # Evaluate H(e^{j 2 pi f / fs}) directly on log-spaced freqs
    n = np.arange(len(h))
    ang = -2.0 * np.pi * np.outer(freqs / fs, n)
    return np.sum(h * np.exp(1j * ang), axis=1)

def make_fig1():
    freqs = np.logspace(np.log10(20.0), np.log10(20000.0), 420)
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.85))

    # Exact 3-band split @ 48 kHz (277 taps)
    fs48 = 48000.0
    h1 = design_lp(277, 250.0, fs48)
    h2 = design_lp(277, 3000.0, fs48)
    H1 = fir_freq_resp(h1, freqs, fs48)
    H2 = fir_freq_resp(h2, freqs, fs48)
    delay1 = np.exp(-1j * 2.0 * np.pi * freqs * 138 / fs48)
    Low  = H1 * H2
    Mid  = (delay1 - H1) * H2
    High = delay1 * (delay1 - H2)
    Sum  = Low + Mid + High

    ax1.semilogx(freqs, 20 * np.log10(np.maximum(np.abs(Low), 1e-5)),  lw=2.0, color="#c9793d", label="Low (< 250 Hz)")
    ax1.semilogx(freqs, 20 * np.log10(np.maximum(np.abs(Mid), 1e-5)),  lw=2.0, color="#3b9e6c", label="Mid (250–3000 Hz)")
    ax1.semilogx(freqs, 20 * np.log10(np.maximum(np.abs(High), 1e-5)), lw=2.0, color="#3b7a8c", label="High (> 3000 Hz)")
    ax1.semilogx(freqs, 20 * np.log10(np.maximum(np.abs(Sum), 1e-5)),  lw=1.3, ls="--", color="#111111", label="Sum ($L+M+H$)")
    ax1.set_ylim(-60, 6)
    ax1.set_title("3-Band Complementary Linear-Phase Crossover (48 kHz, 277 Taps)")
    ax1.set_xlabel("Frequency (Hz)")
    ax1.set_ylabel("Magnitude (dB)")
    ax1.grid(True, which="both", alpha=0.25)
    ax1.legend(loc="lower left")

    # SR-invariance comparison: 44.1 kHz (255 taps) vs 96 kHz (553 taps) vs unscaled 96 kHz (255 taps)
    fl = np.logspace(np.log10(40.0), np.log10(1500.0), 320)
    m44 = np.abs(fir_freq_resp(design_lp(255, 250.0, 44100.0), fl, 44100.0))
    m96_scaled = np.abs(fir_freq_resp(design_lp(553, 250.0, 96000.0), fl, 96000.0))
    m96_fixed  = np.abs(fir_freq_resp(design_lp(255, 250.0, 96000.0), fl, 96000.0))
    ax2.semilogx(fl, 20 * np.log10(np.maximum(m44, 1e-5)), lw=2.2, color="#3b7a8c", label="44.1 kHz (255 taps)")
    ax2.semilogx(fl, 20 * np.log10(np.maximum(m96_scaled, 1e-5)), lw=1.8, ls="--", color="#c9793d", label="96 kHz Scaled (553 taps)")
    ax2.semilogx(fl, 20 * np.log10(np.maximum(m96_fixed, 1e-5)), lw=1.5, ls=":", color="#888888", label="96 kHz Fixed (255 taps, legacy)")
    ax2.set_ylim(-50, 4)
    ax2.set_title("SR-Scaled Low-Band Slope Invariance (250 Hz Split)")
    ax2.set_xlabel("Frequency (Hz)")
    ax2.set_ylabel("Magnitude (dB)")
    ax2.grid(True, which="both", alpha=0.25)
    ax2.legend(loc="lower left")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig1_crossover_sr_invariance.pdf")
    plt.close(fig)

def make_fig2():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.7))
    h48 = design_lp(277, 250.0, 48000.0)
    t_ms = (np.arange(len(h48)) - 138) / 48.0
    ax1.plot(t_ms, h48 * 100.0, lw=1.7, color="#c9793d")
    ax1.axhline(0, color="#666", lw=0.6)
    ax1.set_title("Symmetric Type-I Blackman–Harris Kernel ($N=277$, 48 kHz)")
    ax1.set_xlabel("Tap Offset Relative to Group Delay $\\tau$ (ms)")
    ax1.set_ylabel("Coefficient ($\\times 10^{-2}$)")
    ax1.grid(True, alpha=0.25)

    # 16 factory presets unity-trim verification scatter
    deltas = [-0.23, -0.36, -0.36, -0.46, -0.09, -0.99, -0.58, 0.22,
              -0.34, -0.22, 0.07, 0.35, -0.17, -0.12, -0.42, -0.15]
    idx = np.arange(1, 17)
    ax2.axhspan(-1.05, 1.05, color="#3b7a8c", alpha=0.12, label="Target Band ($\\pm 1.05$ dB)")
    ax2.axhline(0.0, color="#222", lw=0.8, ls="--")
    ax2.bar(idx, deltas, color="#3b9e6c", edgecolor="#333", width=0.62)
    ax2.set_title("16 Presets Delta @ 0.00 dB Master Trim (48 kHz)")
    ax2.set_xlabel("Factory Preset Index")
    ax2.set_ylabel("Out RMS $-$ Ref RMS (dB)")
    ax2.set_xticks(idx)
    ax2.set_ylim(-1.25, 1.25)
    ax2.grid(True, axis="y", alpha=0.25)
    ax2.legend(loc="upper right")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig2_kernel_and_calibration.pdf")
    plt.close(fig)

if __name__ == "__main__":
    make_fig1()
    make_fig2()
    print("Generated Fried Tofu Multiband figures in", FIG_DIR)
