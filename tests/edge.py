# SPDX-License-Identifier: MPL-2.0
"""A volume with a nearly full lane and damaged RIFFs beside valid short files."""
from pathlib import Path
import struct
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
valid=wav(2048,44100)
def edit(i,b):
    return valid[:i]+b+valid[i+len(b):]
items={'Big.wav':wav(43844,44100), 'Tiny.wav':wav(257,22050), 'Short.wav':wav(255),
       'Cut.wav':valid[:-1], 'Align.wav':edit(32,b'\x08\0'),
       'BadLen.wav':edit(40,b'\xff'*4), 'TooFast.wav':edit(24,struct.pack('<I',192000)),
       'Header.wav':edit(16,b'\x03\0\0\0'), 'Unknown.wav':edit(20,b'\x88\x88'),
       'Smallest.wav':wav(256,8000)}
folder(items)
(out/'edge.img').write_bytes(data)
