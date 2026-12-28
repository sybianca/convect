# SPDX-License-Identifier: AGPL-3.0-only
"""Rendus aveugles, gain constant hors moteur et vérification après quantification."""
import argparse
import base64
import csv
import json
from pathlib import Path
import random
import subprocess
import tempfile
from functools import lru_cache

import numpy as np
from scipy.io import wavfile
from scipy.signal import firwin, resample_poly

FS = 48000
ROUTES = ('sum', 'return', 'output')
CASES = (('thermal', 1, 1), ('jet', 3, 2), ('molten', 5, 0))


@lru_cache(maxsize=2)
def kernel(factor):
    # Offline symmetric FIR, 20–24 kHz transition, delay trimmed by resample_poly.
    return firwin(128*factor+1, 22000, fs=FS*factor, window=('kaiser',10))


def render(binary, signal, preset, route, factor=1, **params):
    with tempfile.TemporaryDirectory() as tmp:
        src, dst = Path(tmp)/'mono', Path(tmp)/'stereo'
        if factor != 1:
            signal = resample_poly(signal, factor, 1, window=kernel(factor))
        signal.astype('f4').tofile(src)
        args = [binary, src, dst, str(FS*factor), str(preset), route]
        elapsed = float(subprocess.check_output(args + [f'{k}={v}' for k,v in params.items()]))
        audio = np.fromfile(dst, 'f4').reshape(-1, 2)
        if len(audio) != len(signal) or not np.isfinite(audio).all():
            raise ValueError('Rendu incomplet ou non fini')
        if factor != 1:
            audio = resample_poly(audio, 1, factor, axis=0, window=kernel(factor))
        return audio, elapsed


def meter(audio):
    # loudnorm is only a meter here. Its processed output is discarded.
    cmd = ['ffmpeg','-hide_banner','-nostats','-f','f32le','-ar',str(FS),'-ac','2',
           '-i','pipe:0','-af','loudnorm=print_format=json','-f','null','-']
    log = subprocess.run(cmd, input=audio.astype('<f4').tobytes(),
                         stderr=subprocess.PIPE, check=True).stderr.decode()
    obj = json.loads(log[log.rindex('{'):log.rindex('}')+1])
    values = float(obj['input_i']), float(obj['input_tp'])
    if not np.isfinite(values).all():
        raise ValueError('Niveau non mesurable')
    return values


def player(folder):
    files = {f.name: 'data:audio/wav;base64,'+base64.b64encode(f.read_bytes()).decode()
             for f in folder.glob('*-[ABC].wav')}
    if len(files) != 9:
        raise ValueError('Neuf extraits attendus')
    html = Path(__file__).with_name('listen.html').read_text()
    (folder/'listen.html').write_text(html.replace('<script>', '<script>window.audioFiles='+
                                                  json.dumps(files)+';\n',1))


def compare(binary, folder, mix, seed, factor, quality=False, realtime=False):
    folder.mkdir(exist_ok=True, parents=True)
    rng = random.Random(seed)
    rows = []
    for name, preset, scene in CASES:
        with tempfile.TemporaryDirectory() as tmp:
            src = Path(tmp)/'src'
            subprocess.run([binary,'source',str(scene),src],check=True)
            signal = np.fromfile(src,'f4')
        wavfile.write(folder/f'{name}-dry.wav', FS, signal)
        variants = rng.sample((1,2,4) if quality else ROUTES, 3)
        takes = []
        for variant in variants:
            route, scale = ('sum',variant) if quality else (variant,factor)
            settings = {} if mix is None else {'mix':mix}
            if realtime:
                settings['os'] = scale
                scale = 1
            audio, seconds = render(binary, signal, preset, route, scale, **settings)
            takes.append((audio, *meter(audio), seconds))
        # One common target, lowered for the whole trio if headroom demands it.
        target = min(-20., *(lu - tp - 2 for _,lu,tp,_ in takes))
        for letter, route, (audio, lu, tp, seconds) in zip('ABC', variants, takes):
            path = folder/f'{name}-{letter}.wav'
            scaled = audio.astype('f8') * 10**((target-lu)/20)
            if np.max(np.abs(scaled)) >= 1:
                raise ValueError('Écrêtage')
            wavfile.write(path, FS, np.rint(scaled*32767).astype('<i2'))
            rate, pcm = wavfile.read(path)
            final = pcm.astype('f8')/32768
            measured, peak = meter(final)
            mono = np.repeat(final.mean(axis=1,keepdims=True),2,axis=1)
            mono_lu, _ = meter(mono)
            if rate!=FS or abs(measured-target)>.14 or peak > -1.9:
                raise ValueError((path, measured, target, peak))
            rows.append([path.name,route,round(lu,2),tp,round(target-lu,2),
                         measured,peak,mono_lu,round(seconds,4)])
            print(path,measured,peak,flush=True)
    with (folder/'key.csv').open('w',newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['file','factor' if quality else 'placement','raw_LUFS','raw_dBTP','gain_dB',
                         'LUFS','dBTP','dual_mono_LUFS','engine_seconds'])
        writer.writerows(rows)
    player(folder)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=Path('build-engine/convect-render'))
    parser.add_argument('--out', type=Path)
    parser.add_argument('--realtime', action='store_true', help='Employer le convertisseur temps réel du plugin')
    parser.add_argument('--seed', type=int, default=9137)
    parser.add_argument('--factor', type=int, choices=[1,2,4], default=1)
    parser.add_argument('--mix', type=int, choices=range(101))
    parser.add_argument('--quality', action='store_true', help='Comparer 1×, 2× et 4× avec Drive sur la somme')
    args = parser.parse_args()
    if args.quality and args.factor != 1:
        parser.error('Choisir --quality ou --factor')
    folder = args.out or Path('build/realtime/listening' if args.realtime else 'build/listening')
    compare(args.binary, folder, args.mix, args.seed, args.factor, args.quality, args.realtime)
