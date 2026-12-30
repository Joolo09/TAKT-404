# SPDX-License-Identifier: MPL-2.0
# Run after export24.txt and kit24.txt on copies of the POCKET 90 FAT fixtures.
from pathlib import Path
import numpy as np,io,wave,struct
out=Path('build/host')
data=(out/'out.img').read_bytes()
def pull(i):
 pos=data.index(('MIX%03d  WAV'%i).encode())
 c,n=struct.unpack_from('<HI',data,pos+26)
 p=bytearray()
 while 2<=c<70000:
  assert len(p)<n
  a=(582+c-2)*512
  p+=data[a:a+512]
  c=struct.unpack_from('<I',data,32*512+4*c)[0]
 assert c>=0xffffff8 and len(p)>=n
 with wave.open(io.BytesIO(p[:n])) as f:
  assert f.getframerate()==44100 and f.getsampwidth()==2 and f.getnchannels()==2
  assert n==44+4*f.getnframes()
  x=np.frombuffer(f.readframes(f.getnframes()),'<i2').reshape(-1,2).astype(float)/32768.
  print(i,len(x),np.max(abs(x)),np.std(x))
  assert len(x)==(470400 if i<3 else 470400*2+66150)
  assert .02<np.std(x) and np.max(abs(x))<1
 if i==1:(out/'POCKET90.wav').write_bytes(p[:n])
 return x
a,b,c=[pull(i) for i in [1,2,3]]
assert np.array_equal(a,b) and np.array_equal(a,c[:len(a)])
assert np.std(c[len(a):len(a)*2])>.02
with wave.open(str(out/'keys.wav')) as w:
 x=np.frombuffer(w.readframes(w.getnframes()),'<i2')[::2]
 for j,t in enumerate([.08,1.45]):
  y=x[int(t*44100):int(t*44100)+15000]
  f=np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),441000)))/10
  print('F octave Hz',f)
  assert abs(f-43.65353*2**j)<.4
print('PASS')
