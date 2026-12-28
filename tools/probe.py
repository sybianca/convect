# SPDX-License-Identifier: AGPL-3.0-only
"""Tests hors ligne de repliement, accordage et maintien de la résonance."""
import argparse
import csv
from pathlib import Path
import numpy as np
from compare import FS, ROUTES, CASES, render


def db(x):
    return 20*np.log10(np.maximum(1e-10, x))


def probes(binary, folder, realtime=False):
    def measure(signal, preset, factor, **params):
        if realtime:
            return render(binary,signal,preset,'sum',os=factor,**params)
        return render(binary,signal,preset,'sum',factor,**params)

    folder.mkdir(exist_ok=True, parents=True)
    time = np.arange(2*FS)/FS
    with (folder/'alias.csv').open('w', newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['hz','factor','fundamental_dBFS','residual_dBc','engine_ms'])
        # At f > Nyquist/3 all odd harmonics above the fundamental are out of band.
        # Measure the central second, with integer cycles and no filter boundaries.
        for hz in (8303,9973,13007):
            tone = .45*np.sin(2*np.pi*hz*time)
            for factor in (1,2,4):
                y, seconds = measure(tone,3,factor,feedback=0,drive=20,
                                    hold=1,depth=0,flanger_center=2,mix=100,width=100)
                spectrum = np.abs(np.fft.rfft(y[FS//2:FS+FS//2,0]))*2/FS
                fundamental = spectrum[hz]
                spectrum[[0,hz]] = 0
                residual = np.linalg.norm(spectrum)/fundamental
                writer.writerow([hz,factor,round(db(fundamental),2),round(db(residual),2),
                                 round(seconds*1000,2)])

    pulse = np.zeros(3*FS)
    pulse[0] = .5
    with (folder/'ring.csv').open('w',newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['factor','preset','route','feedback','tone','tail_rms_dBFS','tail_peak_hz'])
        for factor in ((1,2,4) if realtime else (1,)):
            for name, preset, _ in CASES:
                for route in ROUTES:
                    for feedback in (-100,-94,85,94,100):
                        for tone in (800,9400):
                            audio, _ = render(binary,pulse,preset,route,os=factor,mix=100,hold=1,
                                              offset=0,feedback=feedback,tone=tone)
                            tail = audio[-FS:,0].astype('f8')
                            rms = db(np.sqrt(np.mean(tail**2)))
                            peak = np.argmax(abs(np.fft.rfft(tail*np.hanning(FS))))
                            writer.writerow([factor,name,route,feedback,tone,round(rms,2),
                                             int(peak) if rms > -90 else ''])

    if realtime:
        with (folder/'phase.csv').open('w',newline='') as f:
            writer = csv.writer(f)
            writer.writerow(['factor','stages','hz','phase_error_deg','gain_dB'])
            x = np.zeros(FS)
            x[FS//2] = .1
            for factor in (1,2,4):
                for stages in (4,6,8):
                    y, _ = measure(x,5,factor,stages=stages//2-2,hold=1,depth=0,
                                   feedback=0,drive=0,phaser_center=1000,mix=100,width=100)
                    response = np.fft.rfft(y[:,0])/np.fft.rfft(x)
                    for hz in (100,500,1000,2000,5000,10000,18000):
                        ratio = np.tan(np.pi*hz/(FS*factor))/np.tan(np.pi*1000/(FS*factor))
                        expected = np.exp(-2j*stages*np.arctan(ratio))
                        error = np.angle(response[hz]/expected,deg=True)
                        gain = db(abs(response[hz]))
                        writer.writerow([factor,stages,hz,round(error,5),round(gain,5)])
                        if abs(error)>.1 or abs(gain)>.1:
                            raise ValueError('Phase ou gain du passe-tout hors tolérance')

    with (folder/'tuning.csv').open('w',newline='') as f:
        writer = csv.writer(f)
        writer.writerow(['factor','center_ms','expected_hz','measured_hz','error_pct'])
        for factor in (1,2,4):
            for center in (.25,1.4,3):
                x = np.zeros(FS)
                x[FS//2] = .1
                audio, _ = measure(x,3,factor,hold=1,depth=0,feedback=0,
                                  drive=0,flanger_center=center,mix=50,width=100)
                expected = 500/center
                spectrum = abs(np.fft.rfft(audio[:,0],n=FS*10))
                start = int(expected*8)
                found = (start+np.argmin(spectrum[start:int(expected*12)]))/10
                error = 100*(found/expected-1)
                writer.writerow([factor,center,round(expected,2),found,round(error,3)])
                if abs(error)>2:
                    raise ValueError('Accordage hors tolérance')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary',type=Path,default=Path('build-engine/convect-render'))
    parser.add_argument('--out',type=Path)
    parser.add_argument('--realtime',action='store_true')
    args = parser.parse_args()
    probes(args.binary,args.out or Path('build/realtime' if args.realtime else 'build/listening'),args.realtime)
