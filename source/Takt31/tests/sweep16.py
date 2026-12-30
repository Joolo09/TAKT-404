# SPDX-License-Identifier: MPL-2.0
from pathlib import Path
import array,wave,subprocess,sys,os
out=Path('build/host')
host=sys.argv[1] if len(sys.argv)>1 else out/'takt-404_host'
test=out/'ab-test.txt'
test.write_text('''wait 930
master 3900
usbdrive build/host/cut.img
tap SEL
tap SEL
wait 400
expect stalls14 0
spin SELECT 3
wait 700
expect stalls14 0
wav testcue16.wav
spin SELECT -2
wait 11500
wavstop
expect stalls14 0
expect cue_open 0
expect cue 0
expect consistent 1
''')
failed=[]
for slow in sorted(set(range(0,10001,500))|set(range(2400,4001,100))):
 p=subprocess.run([host,test,out],env=dict(os.environ,FM1B_HOST_USB_BLOCK_US=str(slow),FM1B_HOST_USB_CMD_US=str(1500 if slow else 0)),stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
 with wave.open(str(out/'testcue16.wav')) as w:
    a=array.array('h',w.readframes(w.getnframes()))[::2]
 first=next((i for i,v in enumerate(a) if abs(v)>100),-1)
 if p.returncode or first<0 or any(max(map(abs,a[i:i+128]))<2000 for i in range(first+100,first+87900,128)):failed.append(slow)
 print(slow,'onset ms',round(first/44.1,1),'FAIL' if p.returncode else 'OK', [i[-8:] for i in p.stdout.splitlines() if 'stalls14' in i],flush=True)

print('Failed USB delay profiles:',failed)
assert not failed
