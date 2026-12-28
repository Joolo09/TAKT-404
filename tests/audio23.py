# SPDX-License-Identifier: MPL-2.0
"""Run from the application directory after tests/probe.py. Audio A/B using two host executables."""
import sys,wave,subprocess,tempfile
import numpy as np
from pathlib import Path
out=Path(sys.argv[3])
out.mkdir(exist_ok=True,parents=True)
fs=44100
def db(x):return 20*np.log10(max(float(x),1e-12))
def rms(x):return np.sqrt(np.mean(x*x))
def render(name,script):
 with tempfile.TemporaryDirectory() as w:
  w=Path(w)
  p=w/'run.txt'
  p.write_text(script.replace('WAV','wav test.wav')+'\nexpect consistent 1\n')
  for i,host in enumerate(sys.argv[1:3]):
   r=subprocess.run([host,p,w],capture_output=True,text=True)
   if r.returncode: print(name,r.stdout[-500:],r.stderr[-500:]);r.check_returncode()
   buf=(w/'test.wav').read_bytes()
   (w/'test.wav').unlink()
   if i==0: ref=buf
   else: assert buf==ref,name
  f=out/(name+'.wav');f.write_bytes(buf)
  with wave.open(str(f)) as a:
   assert (a.getnchannels(),a.getsampwidth(),a.getframerate())==(2,2,fs)
   x=np.frombuffer(a.readframes(a.getnframes()),'<i2').reshape(-1,2)/32768.
  assert np.max(abs(x))<.999,name
  return x[:,0]
assert not render('idle','wait 920\nmaster 4096\nWAV\nwait 500\nwavstop').any()
start='wait 920\nmaster 4096\nusbdrive build/host/cal.img\ntap SEL\ntap SEL\nwait 550\nturn K2 -1\n'
s=start
for i in range(16):
 s+=f'turn SELECT 1\ntapkey w{i}\ntap SEL\nwait 300\nexpect pad {i}\nexpect loaded 9500\n'
 if i<15:s+='tap SEL\n'
s+='WAV\n'+''.join(f'midi TRS 99 {i+36:02x} 60\nwait 350\n' for i in range(16))+'wavstop\nexpect voices 0\n'
x=render('pads16',s)
levels=[]
for i in range(16):
 a=x[round(fs*(i*.35+.025)):round(fs*(i*.35+.175))]
 levels.append(db(rms(a)))
 freq=np.argmax(abs(np.fft.rfft(a*np.hanning(len(a)),fs)))
 assert abs(freq-220-i*20)<=1,(i,freq)
print('16 calibration pads 220..520 Hz, min/max RMS dBFS',min(levels),max(levels))
assert np.ptp(levels)<1
base=start+'master 2480\ntap SEL\nwait 500\nexpect loaded 42000\ntapkey b0\ntap ENV\nspin K3 100\ntap HOME\nwait 200\n'
for note,vel in [(60,127),(60,64),(48,127),(72,127)]:
 x=render(f'n{note}v{vel}',base+f'WAV\nmidi TRS 90 {note:02x} {vel:02x}\nwait 350\nmidi TRS 80 {note:02x} 00\nwait 350\nwavstop\nexpect voices 0\n')
 a=x[2205:13230]; mag=abs(np.fft.rfft(a*np.hanning(len(a)),fs*2))
 f=np.argmax(mag)/2
 hf=db(np.linalg.norm(mag[10001:])/np.linalg.norm(mag))
 delta=max(abs(np.diff(x[14750:16500])))
 print(note,vel,'Hz',f,'peak dBFS',round(db(max(abs(x))),3),'HF>5k dBc',round(hf,2),'max delta at off',round(delta,5))
 assert abs(f-441*2**((note-60)/12))<=.5 and hf<-60
 assert not x[24500:].any() and delta < 1.15*max(abs(np.diff(a)))
 if note==60 and vel==127: ref=rms(a)
 if vel==64: assert abs(db(rms(a)/ref)-db(64/127))<.1
burst=''.join('midi TRS 90 %02x 58\n'%j for j in range(48,72))
render('steal',base+'tapkey b1\nWAV\n'+burst+'wait 250\nexpect voices 6\npressure14\nwait 40\nexpect voices 4\nmidi TRS b0 7b 00\nwait 350\nexpect voices 0\nwavstop\n')
s=base+'tapkey b1\nWAV\nmidi TRS 90 3c 60\nwait 350\n'
for k in ('K2','K4'):
 for d in (-1,1):
  s+=(f'turn {k} {d}\nwait 10\n')*45
x=render('sweep',s+'midi TRS 80 3c 00\nwait 450\nwavstop\nexpect voices 0\n')
print('Tone/level sweep max sample delta',max(abs(np.diff(x))))
for dest in range(4):
 x=render(f'lfo{dest}',base+f'tapkey b1\ntap LFO\nspin K3 45\nturn K4 {dest}\nWAV\nmidi TRS 90 3c 60\nwait 1700\nmidi TRS 80 3c 00\nwait 400\nwavstop\nexpect voices 0\n')
 assert rms(x)>.01 and not x[-4000:].any()
print('PASS: 12 WAV byte comparisons, no full scale samples')
