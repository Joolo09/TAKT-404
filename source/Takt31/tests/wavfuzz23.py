# SPDX-License-Identifier: MPL-2.0
"""Corrupt WAV inputs via the actual FAT browser. Known-invalid mutations only."""
import random,subprocess,sys
from pathlib import Path
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
r=random.Random(230404)
x=wav(1024,44100)
def poke(off,value):
 return x[:off]+value+x[off+len(value):]
items=[x[:n] for n in range(1,45)]
for off in [4,16,40]:
 for _ in range(14):items.append(poke(off,r.randrange(2**30,2**32).to_bytes(4,'little')))
for off in [20,22,32,34]:
 for _ in range(8):items.append(poke(off,r.randrange(300,65535).to_bytes(2,'little')))
folder({'%03d.wav'%i:b for i,b in enumerate(items+[x])})
img=out/'malformed23.img'
with img.open('wb') as f:
 f.write(data[:start+512*next_c])
 f.truncate(len(data))
lines=['wait 930','usbdrive '+str(img),'tap SEL','tap SEL','wait 700','turn K2 -1']
for i in range(len(items)):
 lines+=['wait 100',f'expect index {i}','tap SEL','expect loaded 0','expect page 10','expect consistent 1','turn SELECT 1']
lines+=['wait 300',f'expect index {len(items)}','tap SEL','expect loaded 1024','expect consistent 1']
p=out/'malformed23.txt';p.write_text('\n'.join(lines)+'\n')
r=subprocess.run([sys.argv[1],p,out],timeout=90,capture_output=True,text=True)
if r.returncode: print(r.stderr[-1000:], [s for s in r.stdout.splitlines() if 'FAIL' in s][:8]);r.check_returncode()
print(len(items),'invalid WAVs rejected and one good WAV loaded')
