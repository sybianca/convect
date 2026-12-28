# SPDX-License-Identifier: AGPL-3.0-only
"""Check Live's stereo master export, converted to floating-point WAV."""
import sys

import numpy as np
from scipy.io import wavfile


def rms(x):
    return np.sqrt(np.mean(np.square(x, dtype=np.float64)))


def check(path):
    rate, audio = wavfile.read(path)
    if audio.dtype != np.float32 or audio.ndim != 2 or audio.shape[1] != 2:
        raise ValueError("Expected stereo 32-bit float WAV")
    if len(audio) < rate * 24 or not np.isfinite(audio).all():
        raise ValueError("Incomplete or non-finite render")
    dry, au, vst = audio[:rate * 24].reshape(3, rate * 8, 2)
    if rms(dry) < .01:
        raise ValueError("Missing dry reference")
    # Keep clear of the Mix ramp and the release of the source.
    for name, signal in (("AU", au), ("VST3", vst)):
        start = rms(signal[:rate] - dry[:rate])
        wet = slice(3 * rate, 5 * rate)
        change = rms(signal[wet] - dry[wet])
        print(f"{name} dry error {start:.3g}, wet difference {change:.3g}")
        if start > 1e-5 or change < .01 or rms(signal[wet]) < .01:
            raise ValueError(f"{name} unexpected Mix response")
    error = rms(au - vst)
    print(f"AU/VST3 error {error:.3g} RMS")
    if error > 1e-5:
        raise ValueError("Format mismatch with Depth fixed at zero")


if __name__ == "__main__":
    check(sys.argv[1])
