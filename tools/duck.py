# SPDX-License-Identifier: AGPL-3.0-only
"""Test du bus auxiliaire mono à 120 BPM. Le kick reste séparé du signal de piste."""
import subprocess
from pathlib import Path
import numpy as np
from scipy.io import wavfile
from compare import FS, render

binary = Path('build-engine/convect-render')
folder = Path('build/ducking')
folder.mkdir(exist_ok=True, parents=True)
source = folder/'pad.f32'
subprocess.run([binary, 'source', '1', source], check=True)
pad = np.fromfile(source, 'f4')
t = np.arange(len(pad))/FS
age = t % .5
kick = .65*np.sin(2*np.pi*(48*age+3*(1-np.exp(-35*age))))*np.exp(-22*age)
kick[(t<1)|(t>=5)|(age>.4)] = 0
key = folder/'kick.f32'
kick.astype('f4').tofile(key)
settings = dict(os=2,duck_source=1,duck_threshold=-18,duck_release=150)
reference,_ = render(binary,pad,1,'sum',**settings)
absent,_ = render(binary,pad,1,'sum',duck=85,duck_dry=20,**settings)
ducked,_ = render(binary,pad,1,'sum',key=key,duck=85,duck_dry=20,**settings)
if not np.array_equal(reference,absent):
    raise ValueError('Réduction sans bus auxiliaire')
if not np.array_equal(reference[5*FS:],ducked[5*FS:]):
    raise ValueError('La boucle a changé après relâchement')
if np.array_equal(reference,ducked):
    raise ValueError('Le kick ne déclenche pas la réduction')
for name, audio in [('kick',kick),('pad',pad),('reference',reference),('ducked',ducked),
                    ('mix-before',reference+kick[:,None]),('mix-after',ducked+kick[:,None])]:
    # Identical gain for every file keeps stem summation and actual attenuation intact.
    scaled = audio*.7
    if np.max(np.abs(scaled))>=1:
        raise ValueError('Écrêtage')
    wavfile.write(folder/(name+'.wav'),FS,np.rint(scaled*32767).astype('<i2'))
print('Signal identique sans bus et après relâchement. Écart crête pendant le kick',
      np.max(np.abs(reference-ducked)))
