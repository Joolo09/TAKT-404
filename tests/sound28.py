# SPDX-License-Identifier: MPL-2.0
"""Pitch anti-aliasing, pass band, limiter, panel & persistence, CPU fallback."""
from support28 import *

tones=[14000,441,7600,9000]
boot=fixture('sound28',{f'T{j}.wav':wav(tone(43000,f=f,amp=19000)) for j,f in enumerate(tones)})
def base(j):
    return boot+([f'turn SELECT {j}'] if j else [])+['tap SEL','wait 1200','expect loaded 43000',
        'tapkey b0','tap ENV','spin K3 100','tap HOME','spin K2 26','master 2480','wait 200']
def play(j,shift,hq,take,env=None):
    cmd=base(j)+['tap OCT-','tap EDIT','expect sound28 1','expect hq28 0']
    cmd+=['turn K4 1' if hq else 'turn K4 -1',f'expect hq28 {hq}', 'wait 70',f'expect hqlive28 {hq}',
        f'wav {take}.wav',f'midi TRS 90 {60+shift:02x} 60','wait 350',
        f'midi TRS 80 {60+shift:02x} 00','wait 350','wavstop','expect voices 0','tap HOME','expect sound28 0']
    run(take,cmd,env)
    x=readwav(take+'.wav')
    assert abs(x).max()<.88 and not x[25000:].any()
    return x[:,0]
def db(x):return 20*np.log10(max(1.e-10,float(x)))
def rms(x):return np.sqrt(np.mean(x*x))
def testtone(j,shift):
    a=play(j,shift,0,f'orig28_{j}_{shift}')[2205:13230]
    b=play(j,shift,1,f'hq28_{j}_{shift}')[2205:13230]
    def peak(x):
        return np.argmax(abs(np.fft.rfft(x*np.hanning(len(x)),88200)))/2
    if not b.any():
        print(f'{tones[j]} Hz step {shift:+d}, dominant {peak(a)} Hz at {db(rms(a)):.2f} dBFS -> digital silence (16-bit PCM window)')
    else:
        print(f'{tones[j]} Hz step {shift:+d}, dominant {peak(a)} -> {peak(b)} Hz, rms {db(rms(a)):.2f} -> {db(rms(b)):.2f} dBFS, delta {db(rms(b)/rms(a)):+.2f} dB')
    if not shift:
        assert np.array_equal(a,b)
    elif j==0:
        assert peak(a)==16100 and db(rms(b)/rms(a))<-50
    else:
        assert abs(peak(b)-tones[j]*2**(shift/12))<=1
        assert abs(db(rms(b)/rms(a)))<.5
testtone(0,12)
testtone(1,12)
testtone(2,12)
testtone(1,0)
testtone(1,-12)
testtone(1,7)
# Two sources of stress, multi-core retry and pressure, must not advance twice.
playback=base(2)+['tapkey b1','tap OCT-','shot group28.png','tap EDIT','expect sound28 1',
    'tap FX','expect hq28 1','turn K1 2','expect boost17 9','turn K2 -1','expect cue17 6',
    'turn K3 12','expect previewGain 84','master 4096','tap GLO','shot soundhelp28.png','tap GLO',
    'wav six28.wav']+['midi TRS 90 43 7f']*6+['wait 100','expect voices 6','expect meter28 1',
    'expect lim28 1','shot sound28.png','pressure14','wait 120','expect voices 4','expect hqlive28 0',
    'wait 2500','expect hqlive28 1','midi TRS b0 7b 00','wait 550','wavstop','expect voices 0',
    'tap HOME','expect page 0','expect sound28 0']
ref=None
for key in ('parallel','TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
    run('sound28_'+key,playback,{key:'1'})
    x=readwav('six28.wav')
    assert abs(x).max()<.88
    if ref is None:ref=x
    else:assert np.array_equal(ref,x)
run('sound28_save',base(1)+['tap OCT-','tap EDIT','turn ALGO 1','tapkey w0','expect meter28 1',
    'tap GLO','tap HOME','wait 1250','tap SAVE','wait 650','tap SAVE','wait 3600','expect presult 2',
    'reboot','wait 1100','expect hq28 1','tap OCT-','tap EDIT','tap FX','expect hq28 0','tap HOME',
    'tap SAVE','turn K1 1','wait 600','tap SEL','tap SEL','wait 3400','expect presult 3','expect hq28 1'])
run('sound28_cue',boot+['tap ENV','turn SELECT 1','tap REC','wait 340','expect sound28 1','expect meter28 1',
    'shot cue28.png','tap HOME','expect sound28 0','expect page 10','expect loaded 0'])
print('PASS: native, transpose, alias, gain, limiter, cue, HQ persisted, single core + dropped job match')
