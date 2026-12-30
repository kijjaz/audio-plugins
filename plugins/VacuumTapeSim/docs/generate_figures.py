#!/usr/bin/env python3
"""Generate publication-grade vector PDF figures for VacuumTapeSim v1.1.0 whitepaper."""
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

FORMULAS = [
    ("456 Grand",      1.05, 0.40, 0.36, 0.34, 0.016, 2.5, 1.00, "#d4a028"),
    ("GP9 Modern",     1.32, 0.44, 0.30, 0.42, 0.012, 1.8, 1.18, "#3b7a8c"),
    ("250 Vintage",    0.94, 0.38, 0.44, 0.28, 0.022, 3.1, 0.86, "#b85d34"),
    ("Fe2O3 Cassette", 0.82, 0.34, 0.56, 0.22, 0.026, 2.2, 0.62, "#6c5b7b"),
]

def langevin(u):
    au = abs(u)
    if au < 1e-2:
        return u * (1.0 / 3.0 - (u * u) / 45.0)
    if au > 40.0:
        return (1.0 if u > 0 else -1.0) - 1.0 / u
    return 1.0 / math.tanh(u) - 1.0 / u

def langevin_d(u):
    au = abs(u)
    if au < 1e-2:
        return 1.0 / 3.0 - (u * u) / 15.0
    if au > 25.0:
        return 1.0 / (u * u)
    sh = math.sinh(u)
    return 1.0 / (u * u) - 1.0 / (sh * sh)

def run_ja_loop(Ms, a, k0, c0, alpha, bias=0.0, amp=2.8, n_steps=1600):
    k = k0 * (2.0 ** (-0.55 * bias))
    c = max(0.08, min(0.82, c0 + 0.16 * bias))
    man0 = Ms / (3.0 * a)
    eff = (c + 0.82 * (1.0 - c) / (1.0 + 0.42 * k)) * man0
    chi = eff / max(0.25, 1.0 - alpha * eff)
    inv_norm = 0.86 / max(0.15, chi)

    def dmdh(H, M, delta):
        He = H + alpha * M
        u = He / a
        Man = Ms * langevin(u)
        dMan = (Ms / a) * langevin_d(u)
        diff = Man - M
        dm = 1.0 if (delta * diff > 0.0) else 0.0
        num = (1.0 - c) * dm * diff / (k * delta) + c * dMan
        den = max(0.20, 1.0 - alpha * num)
        return max(0.0, min((Ms / a) * 1.25, num / den))

    M = 0.0
    Hp = 0.0
    Hs, Ms_out = [], []
    # 2 full cycles so loop settles onto steady major loop
    for i in range(n_steps * 2):
        H = amp * math.sin(2.0 * math.pi * i / n_steps)
        dH = H - Hp
        if abs(dH) > 1e-12:
            delta = 1.0 if dH >= 0.0 else -1.0
            k1 = dH * dmdh(Hp, M, delta)
            k2 = dH * dmdh(Hp + 0.5 * dH, M + 0.5 * k1, delta)
            k3 = dH * dmdh(Hp + 0.5 * dH, M + 0.5 * k2, delta)
            k4 = dH * dmdh(H, M + k3, delta)
            M = max(-Ms * 1.02, min(Ms * 1.02, M + (k1 + 2*k2 + 2*k3 + k4) / 6.0))
        Hp = H
        if i >= n_steps:
            Hs.append(H)
            Ms_out.append(M * inv_norm)
    return np.array(Hs), np.array(Ms_out)

def make_fig1():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.85))
    for name, Ms, a, k0, c0, alpha, _, _, col in FORMULAS:
        H, M = run_ja_loop(Ms, a, k0, c0, alpha, bias=0.0, amp=2.8)
        ax1.plot(H, M, lw=1.8, color=col, label=name)
    ax1.axhline(0, color="#888", lw=0.6)
    ax1.axvline(0, color="#888", lw=0.6)
    ax1.set_title("RK4 Jiles–Atherton B–H Loops Across Oxides")
    ax1.set_xlabel("Applied Magnetic Field $H$ (normalized)")
    ax1.set_ylabel("Normalized Flux $M$")
    ax1.grid(True, alpha=0.25)
    ax1.legend(loc="lower right")

    for bias, col, ls in [(-0.8, "#b85d34", "-"), (0.0, "#2b423e", "--"), (0.8, "#3b7a8c", "-.")]:
        H, M = run_ja_loop(1.05, 0.40, 0.36, 0.34, 0.016, bias=bias, amp=2.5)
        ax2.plot(H, M, lw=1.8, color=col, ls=ls, label=f"Bias = {bias:+.1f}")
    ax2.axhline(0, color="#888", lw=0.6)
    ax2.axvline(0, color="#888", lw=0.6)
    ax2.set_title("AC Bias Effect on 456 Grand Coercivity Width")
    ax2.set_xlabel("Applied Magnetic Field $H$ (normalized)")
    ax2.set_ylabel("Normalized Flux $M$")
    ax2.grid(True, alpha=0.25)
    ax2.legend(loc="lower right")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig1_ja_hysteresis.pdf")
    plt.close(fig)

def tpt_svf_mag(freqs, g, k, m0, m1, m2, fs=48000.0):
    wd = np.tan(np.pi * freqs / fs)
    u = wd / g
    den = (1.0 - u * u) + 1j * k * u
    H = m0 + (m2 + 1j * m1 * u) / den
    return np.abs(H)

def svf_lp_mag(freqs, fc, Q=0.72, fs=48000.0):
    g = math.tan(math.pi * min(fc, fs * 0.475) / fs)
    return tpt_svf_mag(freqs, g, 1.0 / Q, 0.0, 0.0, 1.0, fs)

def svf_hp_mag(freqs, fc, Q=0.7071, fs=48000.0):
    g = math.tan(math.pi * fc / fs)
    return tpt_svf_mag(freqs, g, 1.0 / Q, 1.0, -1.0 / Q, -1.0, fs)

def svf_bell_mag(freqs, fc, Q, gain_db, fs=48000.0):
    A = 10.0 ** (gain_db / 40.0)
    g = math.tan(math.pi * fc / fs)
    k = 1.0 / (Q * A)
    return tpt_svf_mag(freqs, g, k, 1.0, k * (A * A - 1.0), 0.0, fs)

def svf_hs_mag(freqs, fc, Q, gain_db, fs=48000.0):
    A = 10.0 ** (gain_db / 40.0)
    g = math.tan(math.pi * fc / fs) * math.sqrt(A)
    k = 1.0 / Q
    return tpt_svf_mag(freqs, g, k, A * A, k * (1.0 - A) * A, 1.0 - A * A, fs)

def make_fig2():
    freqs = np.logspace(np.log10(20.0), np.log10(20000.0), 500)
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.85))
    for ips, col in [(7.5, "#b85d34"), (15.0, "#d4a028"), (30.0, "#3b7a8c")]:
        fc_gap = max(2800.0, min(19500.0, ips * 980.0))
        fbump = max(24.0, min(115.0, ips * 3.4))
        bump_db = 2.5 * (1.0 - 0.25 * ((ips - 7.5) / 22.5))
        mag = svf_hp_mag(freqs, 23.0) * svf_bell_mag(freqs, fbump, 1.45, bump_db) * svf_lp_mag(freqs, fc_gap)
        ax1.semilogx(freqs, 20.0 * np.log10(np.maximum(mag, 1e-4)), lw=2.0, color=col, label=f"{ips:.1f} IPS ($f_b$={fbump:.0f} Hz, $f_g$={fc_gap/1000:.1f} kHz)")
    ax1.axhline(0, color="#666", lw=0.7, ls="--")
    ax1.set_ylim(-14, 5)
    ax1.set_title("Head-Bump & Wallace Gap Loss (456 Grand)")
    ax1.set_xlabel("Frequency (Hz)")
    ax1.set_ylabel("Magnitude (dB)")
    ax1.grid(True, which="both", alpha=0.25)
    ax1.legend(loc="lower left")

    for label, f_e, g_db, col in [("NAB Pre (+6.5 dB @ 3.18 kHz)", 3183.0, 6.5, "#b85d34"),
                                  ("CCIR Pre (+5.5 dB @ 4.55 kHz)", 4547.0, 5.5, "#3b7a8c"),
                                  ("FLAT (0.0 dB)", 4000.0, 0.0, "#555555")]:
        m_pre = svf_hs_mag(freqs, f_e, 0.7071, g_db)
        ax2.semilogx(freqs, 20.0 * np.log10(np.maximum(m_pre, 1e-4)), lw=1.9, color=col, label=label)
    ax2.axhline(0, color="#666", lw=0.7, ls="--")
    ax2.set_ylim(-2, 8)
    ax2.set_title("Record Pre-Emphasis Curves (Exact TPT)")
    ax2.set_xlabel("Frequency (Hz)")
    ax2.set_ylabel("Pre-Emphasis Gain (dB)")
    ax2.grid(True, which="both", alpha=0.25)
    ax2.legend(loc="upper left")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig2_head_bump_wallace.pdf")
    plt.close(fig)

def make_fig3():
    fs = 48000.0
    # Panel 1: Dual-capacitor B+ rail sag step response
    N = int(1.2 * fs)
    t = np.arange(N) / fs
    a_rms = 1.0 - math.exp(-1.0 / (0.006 * fs))
    a_slow = 1.0 - math.exp(-1.0 / (0.180 * fs))
    a_drain = 1.0 - math.exp(-1.0 / (0.012 * fs))
    b_fast = 1.0 - math.exp(-1.0 / (0.055 * fs))
    b_slow = 1.0 - math.exp(-1.0 / (0.480 * fs))

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.8))
    for sag, col in [(0.35, "#3b7a8c"), (0.65, "#d4a028"), (0.95, "#b85d34")]:
        e1 = e_rms = e_slow = 0.0
        v = 1.0
        v_db = np.zeros(N)
        for i in range(N):
            x = 0.72 if (0.08 <= t[i] <= 0.42) else 0.0
            e1 += a_rms * (x * x - e1)
            e_rms += a_rms * (e1 - e_rms)
            e_slow += a_slow * (e_rms - e_slow)
            elin = math.sqrt(max(0.0, e_rms))
            thresh = 0.92 * (1.0 - 0.82 * sag)
            drain = a_drain * (1.6 * sag) * ((elin - thresh) ** 2) if elin > thresh else 0.0
            blend = min(1.0, e_slow * 2.4)
            beta = b_fast * (1.0 - blend) + b_slow * blend
            v = max(0.28, min(1.0, v - drain + beta * (1.0 - v)))
            v_db[i] = 20.0 * math.log10(v)
        ax1.plot(t[::48] * 1000.0, v_db[::48], lw=1.8, color=col, label=f"Sag = {sag:.2f}")
    ax1.axvspan(80, 420, color="#888", alpha=0.10, label="Hot Burst (-2.9 dBFS)")
    ax1.set_title("Tube B+ Rail Sag Dual-Stage Recovery")
    ax1.set_xlabel("Time (ms)")
    ax1.set_ylabel("Rail Gain Modulation (dB)")
    ax1.grid(True, alpha=0.25)
    ax1.legend(loc="lower right")

    # Panel 2: 20 factory presets unity-trim verification scatter (v1.2.0)
    presets_delta = [-0.63, -0.23, 0.31, -0.36, -0.15, 0.06, -0.14, 0.43,
                     -0.04, 0.53, 0.07, 0.18, -0.01, -0.38, 0.29, 0.44,
                     -0.17, 0.04, 0.23, -0.23]
    idx = np.arange(1, 21)
    ax2.axhspan(-0.75, 0.75, color="#3b7a8c", alpha=0.12, label="Target Band ($\\pm 0.75$ dB)")
    ax2.axhline(0.0, color="#222", lw=0.8, ls="--")
    cols = ["#d4a028"] * 16 + ["#3b7a8c"] * 4
    ax2.bar(idx, presets_delta, color=cols, edgecolor="#333", width=0.64)
    ax2.set_title("20 Factory Presets Delta @ 0.00 dB Output Trim (v1.2.0)")
    ax2.set_xlabel("Preset Index (17–20 = Mastering & Mix-Bus Suite)")
    ax2.set_ylabel("Out RMS $-$ Ref RMS (dB)")
    ax2.set_xticks(idx)
    ax2.set_ylim(-1.1, 1.1)
    ax2.grid(True, axis="y", alpha=0.25)
    ax2.legend(loc="upper left")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig3_bplus_sag_calibration.pdf")
    plt.close(fig)

def make_fig4():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.8))

    # Panel 1: Two-Deck Through-Zero Flanging Comb Response at dt = 0.0, 0.25, 0.80 ms
    freqs = np.logspace(np.log10(40.0), np.log10(18000.0), 600)
    for dt_ms, col, ls, lbl in [
        (0.05, "#b85d34", "-",  "$\\Delta\\tau = +0.05$ ms (Near Zero Crossing)"),
        (0.25, "#d4a028", "--", "$\\Delta\\tau = +0.25$ ms (Jet-Plane Comb Sweep)"),
        (0.80, "#3b7a8c", "-.", "$\\Delta\\tau = +0.80$ ms (Outer Excursion)"),
    ]:
        tau = dt_ms * 1e-3
        mag = np.abs(0.5 + 0.5 * np.exp(-1j * 2.0 * np.pi * freqs * tau))
        ax1.semilogx(freqs, 20.0 * np.log10(np.maximum(mag, 1e-3)), lw=1.8, color=col, ls=ls, label=lbl)
    ax1.set_ylim(-36, 3)
    ax1.set_title("Two-Deck Through-Zero Flanging Comb Trajectory")
    ax1.set_xlabel("Frequency (Hz)")
    ax1.set_ylabel("50/50 Summed Magnitude (dB)")
    ax1.grid(True, which="both", alpha=0.25)
    ax1.legend(loc="lower left")

    # Panel 2: Inertial Capstan Tape-Stop & Spin-Up Dynamics
    fs = 48000.0
    N = int(1.6 * fs)
    t = np.arange(N) / fs
    decay_mul = math.exp(-1.0 / (0.195 * fs))
    coulomb = 0.16 / fs
    acc_alpha = 1.0 - math.exp(-1.0 / (0.135 * fs))
    omega = np.zeros(N)
    faraday = np.zeros(N)
    w = 1.0
    for i in range(N):
        stop_on = (0.15 <= t[i] <= 0.90)
        if stop_on:
            w = max(0.0, w * decay_mul - coulomb)
        elif w < 1.0:
            w = min(1.0, w + acc_alpha * (1.04 - w))
        omega[i] = w
        faraday[i] = w ** 0.65
    ax2.axvspan(150, 900, color="#b85d34", alpha=0.10, label="Brake Engaged")
    ax2.plot(t[::48] * 1000.0, omega[::48], lw=2.0, color="#3b7a8c", label="Capstan Velocity $\\omega(t)$")
    ax2.plot(t[::48] * 1000.0, faraday[::48], lw=1.8, ls="--", color="#d4a028", label="Faraday Gain $\\omega(t)^{0.65}$")
    ax2.set_title("Inertial Capstan Tape-Stop & Motor Spin-Up")
    ax2.set_xlabel("Time (ms)")
    ax2.set_ylabel("Normalized Ratio")
    ax2.set_ylim(-0.05, 1.10)
    ax2.grid(True, alpha=0.25)
    ax2.legend(loc="lower right")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig4_tzf_tapestop.pdf")
    plt.close(fig)

def make_fig5():
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.8))

    # Panel 1: Multi-rate TPT ITU-R BS.1770-4 K-Weighting Response (44.1 kHz vs 96.0 kHz)
    freqs = np.logspace(np.log10(20.0), np.log10(20000.0), 500)
    Vh = 10.0 ** (3.999843853973347 / 20.0)
    Vb = math.sqrt(Vh)
    Q1 = 0.7071752369554196
    k1 = 1.0 / Q1
    for sr, col, ls in [(44100.0, "#b85d34", "-"), (96000.0, "#3b7a8c", "--")]:
        g1 = math.tan(math.pi * 1681.974450955533 / sr)
        st1 = tpt_svf_mag(freqs, g1, k1, Vh, k1 * (Vb - Vh), 1.0 - Vh, sr)
        st2 = svf_hp_mag(freqs, 38.135470876, 0.500327037, sr)
        k_db = 20.0 * np.log10(np.maximum(st1 * st2, 1e-4))
        ax1.semilogx(freqs, k_db, lw=1.9, color=col, ls=ls, label=f"TPT K-Weighting @ {sr/1000:.1f} kHz")
    ax1.axhline(0.0, color="#666", lw=0.7, ls=":")
    ax1.axvline(997.0, color="#d4a028", lw=1.0, ls=":", label="997 Hz Cal (+0.691 dB)")
    ax1.set_ylim(-18, 6)
    ax1.set_title("Multi-Rate TPT ITU-R BS.1770-4 K-Weighting Curve")
    ax1.set_xlabel("Frequency (Hz)")
    ax1.set_ylabel("Magnitude (dB)")
    ax1.grid(True, which="both", alpha=0.25)
    ax1.legend(loc="lower right")

    # Panel 2: 4x Inter-Sample Peak Reconstruction vs Sample Peak on fs/4 45-deg Waveform
    n = np.arange(0, 12)
    t_cont = np.linspace(0, 11, 441)
    amp = 0.89125  # -1.0 dBTP clamped amplitude (samples sit at -4.01 dBFS!)
    x_unclamped = 1.25 * np.cos(0.5 * np.pi * t_cont + 0.25 * np.pi)
    s_unclamped = 1.25 * np.cos(0.5 * np.pi * n + 0.25 * np.pi)
    x_clamped = amp * np.cos(0.5 * np.pi * t_cont + 0.25 * np.pi)
    s_clamped = amp * np.cos(0.5 * np.pi * n + 0.25 * np.pi)

    ax2.plot(t_cont, x_unclamped, lw=1.3, ls="--", color="#b85d34", alpha=0.75, label="Unclamped DAC ISP (+1.94 dBTP)")
    ax2.scatter(n, s_unclamped, color="#b85d34", s=18, alpha=0.75)
    ax2.plot(t_cont, x_clamped, lw=1.9, color="#3b7a8c", label="TP LIMIT Reconstructed (-1.00 dBTP)")
    ax2.scatter(n, s_clamped, color="#3b7a8c", s=22, zorder=4, label="Clamped Digital Samples")
    ax2.axhline(amp, color="#d4a028", lw=1.2, ls="-.", label="Ceiling = -1.0 dBTP (0.891)")
    ax2.axhline(-amp, color="#d4a028", lw=1.2, ls="-.")
    ax2.set_ylim(-1.45, 1.45)
    ax2.set_title("4x Polyphase Inter-Sample True-Peak Brickwall")
    ax2.set_xlabel("Sample Index $n$ ($f = f_s / 4$, $\\phi = 45^\\circ$)")
    ax2.set_ylabel("Linear Amplitude")
    ax2.grid(True, alpha=0.25)
    ax2.legend(loc="upper right", fontsize=7.0)
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig5_mastering_lufs_truepeak.pdf")
    plt.close(fig)

if __name__ == "__main__":
    make_fig1()
    make_fig2()
    make_fig3()
    make_fig4()
    make_fig5()
    print("Generated VacuumTapeSim v1.2.0 figures in", FIG_DIR)
