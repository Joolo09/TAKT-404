# SPDX-License-Identifier: MPL-2.0
from support28 import *
a=fixture('dj32',{'Mono.wav':wav(tone(42000,44100,277,19000))})+['tap SEL','wait 1000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000','tap FX']
for i in [5,39,33]:
    buf=[]
    for action in ['wait 80','tap PLAY']:
        run('transport32',a+[f'spin ALGO {i}',f'expect mfx {i}','midi TRS 90 3d 58','wait 667','wav t32.wav',action,'wait 650','wavstop'])
        buf.append(readwav('t32.wav'))
    assert np.abs(buf[0]).max()>.01
    print(i,np.abs(buf[0]-buf[1]).max())
    assert np.array_equal(*buf)
