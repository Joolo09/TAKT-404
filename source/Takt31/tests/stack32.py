# SPDX-License-Identifier: MPL-2.0
"""Six HQ voices across four lanes plus inserts and per-lane echo."""
from bench28 import *
a=fixture('stack32',{str(i)+'.wav':wav(tone(32000,44100,277+40*i,13000)) for i in range(4)})
a=a[:-1]+['wait 450','tap FX','tap FX','wait 500','expect loaded 32000']
for i in range(4):
    if i:a+=['spin PRESET 1']
    a+=[f'expect pad {i}','expect loaded 32000','tapkey b1','spin K1 7','spin K3 10']
a+=['tap OCT-','tap EDIT','spin K4 1','expect hq28 1','tap HOME','tap FX']
for m in (39,24,22):
    for punch in (0,1):
        s=a+[f'spin ALGO {m}',f'expect mfx {m}']
        if punch:s+=['tap ARP','tap ENV','expect punch32 65']
        s+=['tap OCT+','spin ALGO 3','tap OCT+','tap EDIT','tap OCT+','tap EDIT','expect post 7','tap OCT+']
        s+=[f'midi TRS 99 {36+j%4:02x} 3f' for j in range(6)]
        s+=['wait 50','expect voices 6','wait 15000','expect voices 6','expect consistent 1']
        f=OUT/'stack32.txt'
        f.write_text('\n'.join(s)+'\n')
        if len(sys.argv)<3:
            print(run('stack32',s).splitlines()[-1])
            continue
        bins=list(map(Path,sys.argv[1:3]))[punch:]
        data={b:[] for b in bins}
        for j in range(5):
            for b in (bins if j%2 else bins[::-1]):
                data[b].append(measure(b,f,OUT))
        print(m,punch,*(round(statistics.median(d),3) for d in data.values()),flush=True)
