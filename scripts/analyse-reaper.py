# SPDX-License-Identifier: AGPL-3.0-only
"""Check the interleaved scenarios created by reaper-validation.lua."""
from pathlib import Path
import sys

import numpy as np
from scipy.io import wavfile

build = Path(__file__).resolve().parents[1] / 'build'
source_rate, source = wavfile.read(build / 'ducking/pad.wav')
rate, audio = wavfile.read(sys.argv[1])
assert rate == source_rate == 48000 and audio.shape == (120 * rate, 2)
assert audio.dtype == np.int32 and source.dtype == np.int16
reference = source[:, None] / 32768
# scipy left-aligns 24-bit PCM in signed 32-bit words.
blocks = audio.reshape(3, 5, 8 * rate, 2) / 2**31
active = slice(rate, 5 * rate)


def rms(signal):
    return np.sqrt(np.mean(signal**2))


for fmt, (bypass, dry, chorus, duck, modes) in zip(('AU', 'VST3', 'CLAP'), blocks):
    delta = 20 * np.log10(rms(duck[active]) / rms(chorus[active]))
    errors = [np.max(np.abs(x - reference)) for x in (bypass, dry)]
    print(f'{fmt} bypass {errors[0]:.3g} dry {errors[1]:.3g} duck {delta:.3f} dB')
    assert max(errors) < 1e-6
    assert rms(chorus - reference) > .001 and rms(modes) > .001
    assert np.max(np.abs(chorus - blocks[0, 2])) < 1e-6
    assert delta < -.5
    for part in (slice(rate // 4, rate), slice(6 * rate, None)):
        assert np.max(np.abs(duck[part] - chorus[part])) < 1e-6
