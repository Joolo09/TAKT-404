# SPDX-License-Identifier: MPL-2.0
"""From app directory. Pass host executable, FAT image with DUST 90 in slot 31, output dir."""
from pathlib import Path
import numpy as np, subprocess,sys,wave,os,re,csv
host,img,root=sys.argv[1:4]
root=Path(root);root.mkdir(exist_ok=True,parents=True)
programs=re.findall(r'PROGRAM\("([^"]+)",[^\n]*?,(\d+),(\d+),(\d+),(\d+)\)',Path('rack.inc').read_text())
enum=re.findall(r'X_\w+',Path('rack.inc').read_text().split('X_COUNT')[0])
order=re.findall(r'X_\w+',Path('fx_controls.inc').read_text().split('};')[0])[1:]
assert len(order)==len(programs)==50
start=['wait 930','master 2990','usbdrive '+img,'tap SAVE','turn K1 1','wait 600','turn SELECT 30','wait 800','expect ppads 8','tap SEL','wait 1500','expect presult 3','expect bpm 90','tap FX','expect mfx 22']
def run(cmd):
 script=root/'panel.txt';script.write_text('\n'.join(start+cmd)+'\n')
 p=subprocess.run([host,script,root],capture_output=True,text=True)
 if p.returncode:print(p.stdout[-900:],p.stderr[-500:]);p.check_returncode()
def render(n,k=0,v=0):
 name=f'{n:02}.wav' if not k else 'temp.wav'
 run([f'spin ALGO {n-22}',f'expect mfx {n}',f'spin K{k} {v}' if k else 'wait 1','wait 360','wav '+name,'tap PLAY','wait 2640','wavstop','expect consistent 1'])
 with wave.open(str(root/name)) as f: return np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(np.int32)
dry=render(0)
with (root/'matrix.csv').open('w') as f:
 w=csv.writer(f);w.writerow(['MFX','Name','Peak','Dry delta','K1','K2','K3','K4'])
 for n in range(1,50):
  name,*params=programs[enum.index(order[n])]
  a=render(n)
  assert len(dry)==len(a)
  diffs=[]
  for k in range(1,5):
   b=render(n,k,100 if int(params[k-1])<50 else -100)
   diffs.append(abs(b-a).max())
   assert abs(b).max()<28400
  row=[n,name,abs(a).max(),abs(a-dry).max(),*diffs]
  print(*row,flush=True);w.writerow(row);f.flush()
  assert 0<row[2]<28400
