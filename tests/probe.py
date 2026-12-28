# SPDX-License-Identifier: MPL-2.0
"""Generate a separate FAT32 volume with a full-level 441 Hz sine. No packaged sounds."""
from pathlib import Path
import math, struct
exec(Path('tests/fixture.py').read_text().split('tree=')[0])
def probe(freq,n=42000):
    pcm=b''.join(struct.pack('<h',round(32760*math.sin(2*math.pi*i*freq/44100))) for i in range(n))
    return b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,44100,88200,2,16)+b'data'+struct.pack('<I',len(pcm))+pcm
folder({'Cal.wav':probe(441),**{f'Pad{j:02}.wav':probe(220+j*20,9500) for j in range(16)}})
(out/'cal.img').write_bytes(data)
