# SPDX-License-Identifier: MPL-2.0
from bench28 import *

def script(i,n=6,stack=False,ms=12000):
    if i==50:
        a=boot+['tap GLO','tapkey w7','spin ALGO 1','tap HOME','midi TRS B0 1B 52','tap FX']
    else:a=boot+['tap FX',f'spin ALGO {i}',f'expect mfx {i}']
    if stack==2:a+=['tap ARP','tap ENV']
    if stack:a+=['tap OCT+','spin ALGO 3','tap OCT+','tap EDIT','tap OCT+','tap EDIT','expect post 7','tap OCT+']
    return a+[f'midi TRS 90 {60+j:02x} 3f' for j in range(n)]+['wait 100',f'expect voices {n}',f'wait {ms}',f'expect voices {n}','expect consistent 1']
if __name__=='__main__':
    root=Path(sys.argv[1]).resolve();root.mkdir(exist_ok=True)
    binary=root/'app/build/host/takt-404_host'
    if not binary.exists(): measured(Path(sys.argv[2]).resolve(),root,Path('../base').resolve())
    bins=[Path(sys.argv[3]),binary] if len(sys.argv)>3 else [binary]
    boot=fixture('bench'+root.name,{'Loop.wav':wav(tone(42000))})+['tap SEL','wait 600','expect loaded 42000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000']
    file=root/'run.txt'
    with (root/'times.csv').open('w') as f:
        for i,n,stack in [(0,1,0)]+[(k,6,0) for k in range(51)]+[(k,6,1) for k in (22,23,24,26,31,39,41)]+[(39,6,2)]:
            file.write_text('\n'.join(script(i,n,stack)+['']))
            active=bins[-1:] if i==50 or stack==2 else bins
            times={b:[] for b in active}
            for repeat in range(5 if i==0 or stack else 3):
                for b in (active if repeat%2 else active[::-1]):
                    times[b].append(measure(b,file,root))
            print(i,n,stack,*(round(statistics.median(times[b]),3) if b in times else "" for b in bins),sep=',',file=f,flush=True)
