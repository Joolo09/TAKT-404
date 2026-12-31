# SPDX-License-Identifier: MPL-2.0
"""Software latency from simulated events to the first nonzero/different PCM frame.
The host writes whole blocks; sub-block event position is unknown."""
from support28 import *
a=fixture('time32',{'Mono.wav':wav(tone(42000,44100,997,19000))})+['tap SEL','wait 1000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000']
def take(commands,ms=75):
    run('timing32',a+commands+['wait '+str(ms),'wavstop'])
    return readwav('lat32.wav')[:,0]
for name,cmd in [('TRS','midi TRS 90 3c 60'),('key','key w0 down')]:
    delays=[]
    for gap in range(9):
        x=take(['wait '+str(20+gap),'wav lat32.wav',cmd])
        delays.append(int(np.flatnonzero(abs(x)>1/32768)[0]))
    print('DELAY',name,delays)
    assert max(delays)<882
for name,cmd in [('tone','midi TRS B0 4a 00'),('wet','midi TRS B0 17 00'),('switch','tapkey b2')]:
    base=['tap GLO','tapkey w7','turn ALGO 1','tap HOME','tap FX','tapkey b0','midi TRS 90 3c 60','wait 600','wav lat32.wav']
    ref=take(base+['wait 100'])
    x=take(base+[cmd])
    d=int(np.flatnonzero(abs(x-ref[:len(x)])>1/32768)[0])
    print('DELAY',name,d,'peak',max(abs(x)))
    assert d<882
for hq in [False,True]:
    cmd=['tap OCT-','tap EDIT','turn K4 1','expect hq28 1','tap HOME'] if hq else []
    y=take(cmd+['wav lat32.wav','midi TRS 90 54 60'],400)[800:11825]
    spec=abs(np.fft.rfft(y*np.hanning(len(y))))*4/len(y)
    print('FFT',hq,'3988Hz dBFS',20*np.log10(spec[997]),'peak >5kHz dBFS',20*np.log10(spec[1251:].max()))
a=fixture('anti32',{'High.wav':wav(tone(42000,44100,8000,19000))})+['tap SEL','wait 1000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000']
bins=[]
for hq in [False,True]:
    cmd=['tap OCT-','tap EDIT','turn K4 1','expect hq28 1','tap HOME'] if hq else []
    y=take(cmd+['wav lat32.wav','midi TRS 90 54 60'],400)[800:11825]
    spec=abs(np.fft.rfft(y*np.hanning(len(y))))*4/len(y)
    bins.append(20*np.log10(max(1.e-8,spec[3025])))
    print('ALIAS',hq,'8 kHz x4 -> 12.1 kHz dBFS',bins[-1])
assert bins[1]<bins[0]-15
