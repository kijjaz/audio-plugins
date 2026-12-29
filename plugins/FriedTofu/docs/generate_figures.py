#!/usr/bin/env python3
"""Generate publication-grade vector PDF figures for Fried Tofu v1.1.0 whitepaper."""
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

VT = 0.025864
DIODES = [
    ("Si 1N4148 (Crisp)", 2.52e-9,  1.752, 0.568, 4.0e-12,  "#c9793d"),
    ("Ge 1N34A (Silky)",  200e-12,  2.190, 0.084, 1.2e-12,  "#3b7a8c"),
    ("Schottky BAT41",    2.00e-8,  1.050, 1.200, 2.0e-12,  "#6c5b7b"),
    ("Red LED (Deep)",    9.30e-19, 1.840, 3.500, 18.0e-12, "#b83c34"),
]

def shockley(u, Is, N):
    arg = u / (N * VT)
    if arg <= -40.0:
        return -Is, 0.0
    if arg <= 32.0:
        e = math.exp(arg)
        return Is * (e - 1.0), Is * e / (N * VT)
    e32 = math.exp(32.0)
    gm = Is * e32 / (N * VT)
    i32 = Is * (e32 - 1.0)
    return i32 + gm * (arg - 32.0) * (N * VT), gm

def solve_kvl(vth, req, dA, dB, u_warm=0.0, iters=28):
    _, isA, nA, rsA, _, _ = dA
    _, isB, nB, rsB, _, _ = dB
    u = u_warm
    rA, rB = req + rsA, req + rsB
    for _ in range(iters):
        iA, gA = shockley(u, isA, nA)
        iB, gB = shockley(-u, isB, nB)
        F = u + rA * iA - rB * iB - vth
        Fp = 1.0 + rA * gA + rB * gB
        du = max(-0.35, min(0.35, F / Fp))
        u -= du
        if abs(du) < 1e-10:
            break
    iA, _ = shockley(u, isA, nA)
    iB, _ = shockley(-u, isB, nB)
    return u + rsA * iA - rsB * iB, u

def make_fig1():
    vins = np.linspace(-3.0, 3.0, 300)
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.85))
    for i, d in enumerate(DIODES):
        outs, u = [], 0.0
        for v in vins:
            vo, u = solve_kvl(v, 2200.0, d, d, u)
            outs.append(vo)
        ax1.plot(vins, outs, lw=1.9, color=d[5], label=d[0])
    ax1.plot(vins, vins, lw=0.8, ls="--", color="#888", label="Linear $y=x$")
    ax1.set_ylim(-2.5, 2.5)
    ax1.set_title("Symmetric Anti-Parallel Transfer Curves ($R_{\\mathrm{net}}=2.2\\,\\mathrm{k}\\Omega$)")
    ax1.set_xlabel("Incident Voltage $V_{\\mathrm{in}}$ (V)")
    ax1.set_ylabel("Terminal Voltage $V_{\\mathrm{out}}$ (V)")
    ax1.grid(True, alpha=0.25)
    ax1.legend(loc="upper left")

    pairs = [
        ("Si + Ge (ASYM)", 0, 1, "#c9793d", "-"),
        ("LED + Si (ASYM)", 3, 0, "#b83c34", "--"),
        ("LED + BAT41 (Extreme)", 3, 2, "#6c5b7b", "-."),
    ]
    for lbl, ia, ib, col, ls in pairs:
        outs, u = [], 0.0
        for v in vins:
            vo, u = solve_kvl(v, 1600.0, DIODES[ia], DIODES[ib], u)
            outs.append(vo)
        ax2.plot(vins, outs, lw=1.9, color=col, ls=ls, label=lbl)
    ax2.axhline(0, color="#666", lw=0.6)
    ax2.axvline(0, color="#666", lw=0.6)
    ax2.set_ylim(-2.4, 2.4)
    ax2.set_title("Asymmetric Diode Pairs ($R_{\\mathrm{net}}=1.6\\,\\mathrm{k}\\Omega$)")
    ax2.set_xlabel("Incident Voltage $V_{\\mathrm{in}}$ (V)")
    ax2.set_ylabel("Terminal Voltage $V_{\\mathrm{out}}$ (V)")
    ax2.grid(True, alpha=0.25)
    ax2.legend(loc="upper left")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig1_diode_iv_curves.pdf")
    plt.close(fig)

def make_fig2():
    fs_os = 48000.0 * 4
    f_sig = 5000.0
    r_net = 2200.0
    dA = DIODES[0]
    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(10.2, 3.8))
    for cap_pf, col in [(0.0, "#333333"), (4000.0, "#3b7a8c"), (15000.0, "#c9793d")]:
        c_tot = dA[4] + dA[4] + cap_pf * 1e-12
        g_net = 1.0 / r_net
        g_cap = 2.0 * fs_os * c_tot
        r_eq = 1.0 / (g_net + g_cap)
        u = b_c = 0.0
        n_cyc = int(round(fs_os / f_sig))
        xs, ys = [], []
        for n in range(n_cyc * 6):
            vin = 2.0 * math.sin(2.0 * math.pi * f_sig * n / fs_os)
            vth = (g_net * vin + g_cap * b_c) * r_eq
            vt, u = solve_kvl(vth, r_eq, dA, dA, u, 14)
            b_c = 2.0 * vt - b_c
            if n >= n_cyc * 5:
                xs.append(vin)
                ys.append(vt)
        ax1.plot(xs, ys, lw=1.7, color=col, label=f"$C_p$ = {cap_pf:,.0f} pF")
    ax1.set_title("Reactive WDF Capacitive Hysteresis @ 5 kHz (Si+Si)")
    ax1.set_xlabel("Input Voltage $V_{\\mathrm{in}}$ (V)")
    ax1.set_ylabel("Output Voltage $V_{\\mathrm{out}}$ (V)")
    ax1.grid(True, alpha=0.25)
    ax1.legend(loc="upper left")

    # Harmonic Spectrum comparing SYM Si+Si vs ASYM Si+Ge
    def get_harmonics(ia, ib, drive_db=16.0):
        fs = 192000.0
        f0 = 1000.0
        N = 19200
        d = 10.0 ** (drive_db / 20.0)
        y = np.zeros(N)
        u = 0.0
        for n in range(N):
            vin = 0.25 * d * math.sin(2.0 * math.pi * f0 * n / fs)
            y[n], u = solve_kvl(vin, 1600.0, DIODES[ia], DIODES[ib], u)
        spec = np.abs(np.fft.rfft(y * np.hanning(N)))
        k0 = int(round(f0 * N / fs))
        fund = max(spec[k0], 1e-12)
        return np.array([20.0 * math.log10(max(spec[k0 * h] / fund, 1e-5)) for h in range(1, 10)])

    hs = np.arange(1, 10)
    h_sym = get_harmonics(0, 0)
    h_asym = get_harmonics(0, 1)
    w = 0.36
    ax2.bar(hs - w/2, h_sym, width=w, color="#3b7a8c", edgecolor="#222", label="Si + Si (SYM: Odd)")
    ax2.bar(hs + w/2, h_asym, width=w, color="#c9793d", edgecolor="#222", label="Si + Ge (ASYM: Odd+Even)")
    ax2.set_xticks(hs)
    ax2.set_xticklabels([f"H{h}" for h in hs])
    ax2.set_ylim(-65, 5)
    ax2.set_title("Harmonic Spectrum (+16 dB Drive, 1 kHz Fundamental)")
    ax2.set_ylabel("Level Relative to H1 (dBc)")
    ax2.grid(True, axis="y", alpha=0.25)
    ax2.legend(loc="upper right")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig2_reactive_wdf_harmonics.pdf")
    plt.close(fig)

def make_fig3():
    fig, ax = plt.subplots(figsize=(9.0, 3.0))
    deltas = [-0.67, -0.61, 0.19, -0.28, 0.06, -0.35, -0.34, 0.12,
               0.47, 0.80, 0.29, 0.43, -0.57, -0.05, -0.07, 0.71]
    idx = np.arange(1, 17)
    ax.axhspan(-0.85, 0.85, color="#3b7a8c", alpha=0.12, label="Target Band ($\\pm 0.85$ dB)")
    ax.axhline(0.0, color="#222", lw=0.8, ls="--")
    ax.bar(idx, deltas, color="#c9793d", edgecolor="#333", width=0.62)
    ax.set_title("Fried Tofu v1.1.0: 16 Factory Presets Delta @ 0.00 dB Trim (48 kHz Program Audio)")
    ax.set_xlabel("Factory Preset Index")
    ax.set_ylabel("Out RMS $-$ Ref RMS (dB)")
    ax.set_xticks(idx)
    ax.set_ylim(-1.15, 1.15)
    ax.grid(True, axis="y", alpha=0.25)
    ax.legend(loc="upper left")
    plt.tight_layout()
    fig.savefig(FIG_DIR / "fig3_preset_calibration.pdf")
    plt.close(fig)

if __name__ == "__main__":
    make_fig1()
    make_fig2()
    make_fig3()
    print("Generated Fried Tofu figures in", FIG_DIR)
