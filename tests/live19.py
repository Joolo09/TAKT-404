# SPDX-License-Identifier: MPL-2.0
"""Exercise all switches under transport. Same arguments as fx19.py."""
from pathlib import Path
exec(Path("tests/fx19.py").read_text().split("dry=render")[0])
lines=['spin ALGO -22','tap PLAY']
for n in range(1,50):
 lines+=['spin ALGO 1','wait 60',f'expect mfx {n}','expect fxactive 1','tap EDIT',
 'expect page 3','expect fxactive 0','key b6 down','wait 72','expect fxactive 1',
 'key b6 up','wait 80','expect fxactive 0','tap EDIT','expect fxactive 1','tapkey b5','expect bypass 1',
 'expect fxactive 0','tapkey b5','expect fxactive 1','tap SEL','tap SEL','expect fxlimit 1',
 'press ENV','wait 55','expect mute_fx 1','release ENV','wait 80','expect mute_fx 0',
 'tapkey b8','expect fxmask 13','tapkey b8','expect fxmask 15','expect consistent 1']
run(lines+['tap PLAY','expect seq 0','expect consistent 1'])
print('49/49 PLAY, EDIT, GRAB, bypass, FX Limit, ENV, mask OK',flush=True)
lines=['tap OCT+','expect bus 2','tap PLAY']
for n in range(1,10):
 lines+=['turn ALGO 1',f'expect bus2 {n}','expect fxlive 1','tap EDIT','expect fxlive 0',
 'tap EDIT','tap GLO','expect parallel 1','tap GLO','expect parallel 0',
 'spin K1 100','turn SELECT -1','expect postK1 99','spin K4 -100','turn SELECT 1','expect postK4 1',
 'expect consistent 1']
for n in range(1,10):
 lines += ['turn ALGO 2' if n==1 else 'turn ALGO 1',f'expect bus2 {n}','expect postK1 99','expect postK4 1']
run(lines+['tap PLAY','expect consistent 1'])
print('BUS 2 9/9 programs toggle, fine control, route & recall OK',flush=True)
for n in range(1,50):
 def capture(command):
  run([f'spin ALGO {n-22}',command,'wait 540','wav pass.wav','tap PLAY','wait 1160','wavstop','expect consistent 1'])
  with wave.open(str(root/'pass.wav')) as f:return f.readframes(f.getnframes())
 assert capture('tap EDIT')==capture('wait 79\nspin K4 -100'),n
print('49/49 EDIT off = Mix 0 sample-for-sample',flush=True)
