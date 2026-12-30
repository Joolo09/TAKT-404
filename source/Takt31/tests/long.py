# SPDX-License-Identifier: MPL-2.0
"""Generate musical test tones, including a long file with a different tail."""
from pathlib import Path
import math,struct
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
def tone(hz, seconds, freq, last=0):
    def part(f):
        return b''.join(struct.pack('<h',round(31300*math.sin(2*math.pi*i*f/hz))) for i in range(hz))
    pcm=part(freq)*seconds+(part(last)*2 if last else b'')
    return b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,hz,hz*2,2,16)+b'data'+struct.pack('<I',len(pcm))+pcm
folder({'Take.wav':tone(44100,12,1200,440),'48k.wav':tone(48000,2,12000),'High.wav':tone(44100,2,16000),'Tiny':{'96.wav':tone(96000,1,1800)}})
(out/'cut.img').write_bytes(data)
