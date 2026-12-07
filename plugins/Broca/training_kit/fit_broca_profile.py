#!/usr/bin/env python3
"""
Broca v0.1.0 — Custom Neural-Articulatory Voice Profile Builder (.broca)

Analyzes a folder of dry vocal/speech recordings (.wav) into a lightweight,
zero-dependency JSON '.broca' profile (< 16 KB) ready to load directly into
the Broca VST3/AU/Standalone plugin. Works out-of-the-box with Python's
standard library (uses NumPy/SoundFile automatically if installed).
"""

import argparse
import glob
import json
import math
import os
import statistics
import struct
import wave

try:
    import numpy as np
except ImportError:
    np = None

try:
    import soundfile as sf
except ImportError:
    sf = None


def read_wav_mono_44k(path: str) -> list:
    if sf is not None and np is not None:
        audio, sr = sf.read(path, always_2d=False)
        if audio.ndim > 1:
            audio = np.mean(audio, axis=1)
        if sr != 44100 and len(audio) > 16:
            new_len = int(round(len(audio) * 44100.0 / sr))
            audio = np.interp(np.linspace(0, len(audio) - 1, new_len), np.arange(len(audio)), audio)
        return audio.astype(float).tolist()

    with wave.open(path, "rb") as wf:
        sr = wf.getframerate()
        n_ch = wf.getnchannels()
        sw = wf.getsampwidth()
        n_frames = wf.getnframes()
        raw = wf.readframes(n_frames)

    samples = []
    if sw == 2:
        fmt = f"<{n_frames * n_ch}h"
        vals = struct.unpack(fmt, raw)
        scale = 1.0 / 32768.0
        for i in range(0, len(vals), n_ch):
            samples.append(sum(vals[i:i + n_ch]) * scale / n_ch)
    elif sw == 3:
        scale = 1.0 / 8388608.0
        step = 3 * n_ch
        for i in range(0, len(raw), step):
            s_acc = 0.0
            for c in range(n_ch):
                b = raw[i + 3 * c:i + 3 * c + 3]
                val = int.from_bytes(b, byteorder="little", signed=True)
                s_acc += val * scale
            samples.append(s_acc / n_ch)
    elif sw == 4:
        fmt = f"<{n_frames * n_ch}i"
        vals = struct.unpack(fmt, raw)
        scale = 1.0 / 2147483648.0
        for i in range(0, len(vals), n_ch):
            samples.append(sum(vals[i:i + n_ch]) * scale / n_ch)
    else:
        raise ValueError(f"Unsupported WAV sample width: {sw} bytes")

    if sr != 44100 and len(samples) > 16:
        new_len = int(round(len(samples) * 44100.0 / sr))
        ratio = (len(samples) - 1) / max(1, new_len - 1)
        resampled = []
        for k in range(new_len):
            pos = k * ratio
            idx = int(pos)
            frac = pos - idx
            s0 = samples[idx]
            s1 = samples[min(len(samples) - 1, idx + 1)]
            resampled.append(s0 + frac * (s1 - s0))
        return resampled

    return samples


def goertzel_mag(frame: list, freq_hz: float, sr: int = 44100) -> float:
    n = len(frame)
    k = int(0.5 + (n * freq_hz) / sr)
    omega = (2.0 * math.pi * k) / n
    coeff = 2.0 * math.cos(omega)
    s_prev = 0.0
    s_prev2 = 0.0
    for x in frame:
        s = x + coeff * s_prev - s_prev2
        s_prev2 = s_prev
        s_prev = s
    power = s_prev2 * s_prev2 + s_prev * s_prev - coeff * s_prev * s_prev2
    return math.sqrt(max(0.0, power)) / max(1, n)


def estimate_f0_amdf(frame: list, sr: int = 44100) -> float:
    n = min(len(frame), 1024)
    min_lag = int(sr / 360.0)
    max_lag = min(n // 2, int(sr / 70.0))
    if max_lag <= min_lag:
        return 0.0
    best_lag = 0
    best_diff = 1e9
    energy = sum(abs(x) for x in frame[:n]) / n
    if energy < 0.015:
        return 0.0
    for lag in range(min_lag, max_lag, 2):
        diff = 0.0
        count = n - lag
        for i in range(0, count, 4):
            diff += abs(frame[i] - frame[i + lag])
        diff /= max(1, count // 4)
        if diff < best_diff:
            best_diff = diff
            best_lag = lag
    if best_diff > 0.65 * energy or best_lag == 0:
        return 0.0
    return float(sr) / float(best_lag)


def clamp(v: float, lo: float, hi: float) -> float:
    return max(lo, min(hi, v))


def fit_profile_from_audio(input_dir: str, name: str, author: str, output_path: str) -> None:
    patterns = ["*.wav", "*.WAV"]
    if sf is not None:
        patterns.extend(["*.flac", "*.aiff", "*.aif"])
    files = []
    for pat in patterns:
        files.extend(glob.glob(os.path.join(input_dir, pat)))

    if not files:
        raise FileNotFoundError(f"No audio files found in '{input_dir}'")

    sr = 44100
    win = 1024
    hop = 2048
    erb_centers = [180.0, 480.0, 1150.0, 2350.0, 4100.0, 6400.0]

    f0_list = []
    tilt_list = []
    sib_list = []
    band_means = [0.0] * 6
    valid_frames = 0

    for fpath in sorted(files):
        y = read_wav_mono_44k(fpath)
        peak = max((abs(x) for x in y), default=0.0)
        if peak > 1e-5:
            inv = 0.85 / peak
            y = [x * inv for x in y]

        for start in range(0, len(y) - win, hop):
            seg = y[start:start + win]
            rms = math.sqrt(sum(x * x for x in seg) / win)
            if rms < 0.012:
                continue

            f0 = estimate_f0_amdf(seg, sr)
            if f0 > 0.0:
                f0_list.append(f0)

            mags = [goertzel_mag(seg, fc, sr) + 1e-6 for fc in erb_centers]
            tot = sum(mags)
            for b in range(6):
                band_means[b] += (mags[b] / tot) * 6.0

            low_e = mags[0] + mags[1]
            high_e = mags[3] + mags[4]
            sib_e = mags[4] + mags[5]
            tilt_list.append(high_e / (low_e + 1e-5))
            sib_list.append(sib_e / (low_e + sib_e + 1e-5))
            valid_frames += 1

    if valid_frames == 0:
        raise RuntimeError("Recordings were too quiet to extract vocal features.")

    band_means = [bm / valid_frames for bm in band_means]
    median_f0 = statistics.median(f0_list) if f0_list else 132.0
    median_tilt = statistics.median(tilt_list)
    median_sib = statistics.median(sib_list)

    est_tract_cm = clamp(21.8 - (median_f0 - 85.0) * 0.042, 13.0, 22.0)
    length_ratio = 17.5 / est_tract_cm

    glottal_rd = clamp(1.55 - 1.15 * median_tilt, 0.45, 2.35)
    aspiration = clamp(0.08 + 0.32 * max(0.0, glottal_rd - 0.8), 0.05, 0.65)
    sibilance = clamp(0.35 + 1.10 * median_sib, 0.25, 1.15)

    weights = [
        [-0.35,  0.55,  0.95,  0.20, -0.15, -0.25,  0.40,  0.10],
        [-0.50, -0.45,  0.10,  0.95,  0.65,  0.15,  0.10,  0.15],
        [ 0.60,  0.35, -0.20, -0.45,  0.30, -0.20, -0.15, -0.10],
        [-0.40, -0.30, -0.10,  0.20,  0.55,  1.10,  0.85,  0.00],
        [ 0.25,  0.15,  0.10,  0.15,  0.05, -0.10,  0.20,  1.05],
        [ 0.30,  0.25,  0.35,  0.30,  0.20, -0.35,  0.45,  0.15],
        [ 0.35,  0.15,  0.00, -0.25, -0.30, -0.10,  0.00, -0.20],
        [ 0.10,  0.20,  0.25,  0.15,  0.10,  0.25,  0.75,  0.05],
    ]

    # Personalize jaw/tongue sensitivity using speaker's ERB spectral profile
    for c in range(6):
        dev = clamp((band_means[c] - 1.0) * 0.25, -0.35, 0.35)
        weights[0][c] = round(clamp(weights[0][c] + dev, -1.5, 1.5), 4)
        weights[1][c] = round(clamp(weights[1][c] - 0.5 * dev, -1.5, 1.5), 4)

    flat_weights = [round(val, 4) for row in weights for val in row]

    profile = {
        "format": "BROCA-0.1",
        "name": name,
        "category": "Custom Voice",
        "author": author,
        "description": f"Fitted from {len(files)} file(s) (f0={median_f0:.1f} Hz, L={est_tract_cm:.1f} cm)",
        "archetype_index": 0,
        "base_tract_length_cm": round(est_tract_cm, 2),
        "base_pitch_hz": round(median_f0, 2),
        "glottal_rd": round(glottal_rd, 3),
        "aspiration_level": round(aspiration, 3),
        "sibilance_crispness": round(sibilance, 3),
        "nasal_coupling": 0.16,
        "subharmonic_depth": 0.06,
        "formant_sharpness": 1.08,
        "internal_calibration_scalar": 1.34,
        "formant_anchors_hz": [
            round(500.0 * length_ratio, 1),
            round(1500.0 * length_ratio, 1),
            round(2500.0 * length_ratio, 1),
            round(3500.0 * length_ratio, 1),
            round(4500.0 * length_ratio, 1),
        ],
        "formant_bandwidths_hz": [75.0, 105.0, 145.0, 210.0, 290.0],
        "encoder_bias": [0.0] * 8,
        "encoder_weights_flat": flat_weights,
    }

    out_dir = os.path.dirname(os.path.abspath(output_path))
    if out_dir:
        os.makedirs(out_dir, exist_ok=True)
    with open(output_path, "w", encoding="utf-8") as f:
        json.dump(profile, f, indent=2)

    print(f"[OK] Saved Broca profile -> {output_path}")
    print(f"     Speaker f0: {median_f0:.1f} Hz | Tract Length: {est_tract_cm:.2f} cm | Glottal Rd: {glottal_rd:.2f}")


def main():
    parser = argparse.ArgumentParser(description="Fit a custom .broca voice profile from audio files.")
    parser.add_argument("--input_dir", required=True, help="Directory of dry vocal .wav files")
    parser.add_argument("--name", default="Custom Voice", help="Display name inside Broca")
    parser.add_argument("--author", default="User", help="Profile author")
    parser.add_argument("--output", default="custom_voice.broca", help="Output .broca path")
    args = parser.parse_args()

    fit_profile_from_audio(args.input_dir, args.name, args.author, args.output)


if __name__ == "__main__":
    main()
