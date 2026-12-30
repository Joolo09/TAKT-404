# SPDX-License-Identifier: MPL-2.0
"""Performance regressions: measure rendered audio, not just UI indicators."""
from pathlib import Path
exec(Path('tests/seq_audio.py').read_text().split('times=init+')[0])
pads=init[:-1]
for r,div in enumerate([2,3,4,6,8,12,16,24]):
    delta=r-4
    controls=[f'turn SELECT {delta}'] if delta else []
    play=pads+['tap PLAY','expect page 0','expect seq 1','key b6 down','wait 25']+controls
    play+=['wait 140',f'expect roll15 {r}','expect bpm 120','wav roll15.wav',
           'key w0 down','wait 1530','key w0 up','key b6 up','wait 200','wavstop',
           'expect roll 0','expect page 0','expect seq 1','tap PLAY','expect consistent 1']
    if r==5:play.insert(play.index('wav roll15.wav'),'shot roll15.png')
    run('interval-'+str(r),play)
    pcm=samples('roll15')
    starts=attacks(pcm)
    period=44100/div
    error=max(abs(s-starts[0]-i*period) for i,s in enumerate(starts))
    print('period',period,'frames, hits',len(starts),'max error',error,flush=True)
    assert error<=2 and len(starts)==int(1.530*div)+1
    if r==7:
        for mode in ('TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
            run('roll-stress',play,mode)
            assert pcm==samples('roll15')
# Count-in can be cancelled, and ignores MIDI taps until it is complete.
run('count15',init+['tap OCT-','turn ALGO 1','tap HOME','expect page 0','tap REC',
    'expect padrec 1','expect pre15 >0','midi TRS 99 24 65','wait 120','tap REC',
    'expect padrec 0','expect seq 0','expect used12 0','tap REC','wait 2050',
    'expect pre15 0','midi TRS 99 24 65','wait 110','tap REC','tap PLAY',
    'expect page 0','expect seq 0','expect used12 1','expect consistent 1'])
run('midi15',pads+['wav overdub15.wav','tap REC','wait 10','midi TRS 99 24 65',
    'wait 120','midi TRS 89 24 00','tap REC','expect seq 1','expect rec 0',
    'wait 2050','wavstop','tap PLAY','tap SEQ','turn SELECT 1','expect hit12 60',
    'expect vel12 101','tapkey b5','expect redo15 1','expect used12 0','tapkey b5',
    'expect redo15 0','expect hit12 60','tapkey b5','tapkey w4','expect redo15 0',
    'expect step4 60','expect step1 0','expect consistent 1'])
pulses=attacks(samples('overdub15'))
assert len(pulses)==2 and 88000<pulses[1]-pulses[0]<91000,pulses
print('Monitored hit / first replay',pulses)
run('layer15',init+['tapkey w0','turn ALGO 1','tapkey w0','expect layers 1','turn ALGO -1',
    'tapkey w0','expect layers 0','turn ALGO 1','expect hit12 60','tapkey b5','expect layers 1',
    'expect hit12 60','tapkey b5','expect layers 0','expect hit12 60','expect consistent 1'])
# Copy a pad into the same underlying lane and alter only the copy.
run('mix15',pads+['tap EDIT','tap OCT+','spin ALGO -5','wait 100','turn PRESET 3',
    'expect dest15 4','tap SEL','tap HOME','turn PRESET 4','expect loaded 880',
    'turn K1 12','turn K4 -20','expect level 45','expect tune 12','turn PRESET -4',
    'expect level 85','expect tune 0','wait 200','wav original.wav','tapkey w0','wait 120',
    'wavstop','wav copy.wav','tapkey w4','wait 120','wavstop','expect consistent 1'])
def pulse_info(s):
    a=samples(s)
    m=max(map(abs,a))
    active=[i for i,x in enumerate(a) if abs(x)>m*.1]
    return (m,active[-1]-active[0])
peak,n=pulse_info('original')
soft,h=pulse_info('copy')
print('Source / tuned copy (peak and duration)',(peak,n),(soft,h),flush=True)
assert 0.30<soft/peak<0.72 and .40<h/n<.61
# Twelve live strikes in four TR steps. Stop, edit the cluster as a
# group, save and power-cycle. All twelve must sound on the next pass.
triplets=pads+['key b6 down','wait 20','turn SELECT 3','expect roll15 7',
    'press REC','wait 4','release REC','key w0 down','wait 493','key w0 up','key b6 up',
    'wait 35','tap REC','tap PLAY','expect seq 0','expect attacks13 12','expect layers >7',
    'tap SEQ','tapkey w0','expect hit12 0','tapkey b5','expect hit12 60',
    'tapkey b6','turn K1 -5','expect vel12 90','turn K2 1','wait 1900',
    'shot rolls-grid15.png','tap HOME','tap SAVE','tap SAVE','wait 2000','expect presult 2',
    'reboot','wait 940','expect roll15 7','expect layers >7','expect consistent 1',
    'master 3900','wav savedroll.wav','tap PLAY','wait 600','tap PLAY','wavstop',
    'expect seq 0','expect consistent 1']
run('roll-recall',triplets)
times=attacks(samples('savedroll'))
print('After save and reboot, 1/32T hit positions:',times,flush=True)
assert len(times)==12 and max(abs(t-times[0]-i*1837.5) for i,t in enumerate(times))<=345
run('roll-loop',pads+['tapkey b1','key b6 down','wait 20','key w0 down','wait 380',
    'key w0 up','key b6 up','wait 260','expect voices 0','expect padmask 0','expect consistent 1'])
print('Session 15 passed')
