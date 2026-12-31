# SPDX-License-Identifier: MPL-2.0
from bench28 import *
import csv
def script(i,n=6,stack=False,ms=12000):
    a=boot+['tap FX',f'spin ALGO {i}',f'expect mfx {i}']
    if stack:a+=['tap OCT+','turn ALGO 3','tap OCT+','tap EDIT','tap OCT+','tap EDIT','expect post 7','tap OCT+']
    return a+[f'midi TRS 90 {60+j:02x} 3f' for j in range(n)]+['wait 100',f'expect voices {n}',f'wait {ms}',f'expect voices {n}','expect consistent 1']
if __name__=='__main__':
    root=Path(sys.argv[1]).resolve();root.mkdir(exist_ok=True)
    binary=root/'app/build/host/takt-404_host'
    if not binary.exists(): measured(Path(sys.argv[2]).resolve(),root,Path('../base').resolve())
    boot=fixture('bench'+root.name,{'Loop.wav':wav(tone(42000))})+['tap SEL','wait 1000','expect loaded 42000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000']
    file=root/'run.txt'
    with (root/'times.csv').open('w') as f:
        for i,n,stack in [(0,1,0)]+[(k,6,0) for k in range(50)]+[(k,6,1) for k in (22,23,24,26,31,39,41)]:
            file.write_text('\n'.join(script(i,n,stack)+['']))
            times=[measure(binary,file,root) for _ in range(5 if i==0 or stack else 3)]
            print(i,n,stack,round(statistics.median(times),3),sep=',',file=f,flush=True)
