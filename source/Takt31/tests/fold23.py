# SPDX-License-Identifier: MPL-2.0
"""Diagnostic only. Positive pitch shifts can alias. Do not monitor this HF test."""
import subprocess,sys,numpy as np
from pathlib import Path
exec(Path("tests/probe.py").read_text().split("folder({'Cal.wav'")[0])
folder({'High.wav':probe(16000)})
img=out/'hf23.img'
with img.open('wb') as f:
 f.write(data[:start+512*next_c])
 f.truncate(len(data))
p=out/'high23.txt'
p.write_text('''wait 930
master 2480
usbdrive build/host/hf23.img
tap SEL
tap SEL
wait 500
turn K2 -1
tap SEL
wait 500
expect loaded 42000
tapkey b0
wav high23.wav
midi TRS 90 48 7f
wait 330
wavstop
''')
for host in sys.argv[1:]:
 subprocess.run([host,p,out],check=True,stdout=subprocess.DEVNULL)
 with wave.open(str(out/'high23.wav')) as w:
  x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2)[2205:11025,0]/32768.
 spec=abs(np.fft.rfft(x*np.hanning(len(x))))*4/len(x)
 print(host,'16 kHz +12 st: strongest bin',int(np.argmax(spec))*5,'Hz, peak',round(20*np.log10(max(max(spec),1e-10)),2),'dBFS')
