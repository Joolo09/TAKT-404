# SPDX-License-Identifier: MPL-2.0
"""Run from Takt31. Optional second executable for bitwise comparison."""
from support28 import *
import sys
a=fixture('matrix32',{'Mono.wav':wav(tone(42000,44100,277,19000))})+['tap SEL','wait 1000','expect loaded 42000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000','tap FX']
for i in range(50):
    s=a+[f'spin ALGO {i}',f'expect mfx {i}','midi TRS 90 3d 58','wav mx32.wav','wait 1100','tap EDIT','wait 160','tap EDIT','wait 340','wavstop','expect consistent 1']
    data=[]
    for b in sys.argv[1:]:
        run.__globals__['HOST']=Path(b)
        run('mx32',s)
        x=readwav('mx32.wav')
        assert 0<np.abs(x).max()<.88,(i,np.abs(x).max())
        data.append(x)
    assert data and all(np.array_equal(x,data[0]) for x in data),(i,'delta')
    print(i,'OK')
