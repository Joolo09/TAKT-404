# SPDX-License-Identifier: MPL-2.0
"""Regressions for USB changes, local-off, overlay exits and rapid gestures."""
from support28 import *

x=tone(43500)
boot=fixture('panel28',{'Room.wav':wav(x)})
loaded=boot+['tap SEL','wait 1200',crc(x)]
lab=loaded+['tap EDIT','tap OCT+','tap LFO','expect lab27 1','tap SEQ','expect loop28 1']
reconnect=['usbdrive out','wait 350','expect connected28 0','expect cue 1','expect loop28 1',
    'usbdrive build/host/panel28.img','wait 1400','expect connected28 1','expect cue 1','expect loop28 1']
run('cable28',lab+reconnect+['tap REC','expect dry27 1']+reconnect+[
    'tap HOME','expect lab27 0','expect cue 0',crc(x)])
run('local28',loaded+['tap GLO','tapkey w7','turn K4 -1','expect local28 0','tap HOME','tap OCT-','tap EDIT',
    'expect sound28 1','tap SEL','wait 90','expect voices 0','tap HOME','tap GLO','tapkey w7','turn K4 1','expect local28 1',
    'tap HOME','tap OCT-','tap EDIT','tap SEL','wait 90','expect voices 1','tap HOME',crc(x)])
# A file audition must stop on disconnect, unlike the independent RAM loop.
run('cut_detach28',boot+['tap EDIT','tap SEQ','wait 850','expect loop28 1','usbdrive out',
    'wait 550','expect connected28 0','expect region 0','expect loop28 0','expect cue 0',
    'usbdrive build/host/panel28.img','wait 1400','expect root 1','expect connected28 1',
    'tap EDIT','expect region 1','tap HOME','tap LFO','expect ram28 1','tap OCT+','tap HOME',
    'expect capA 44100','expect capC 44100','tap SEL','wait 1400',crc(x)])
# Repeatedly strike the same key while changing controls, including when
# the secondary worker declines a job. No held pad or unbalanced note-off.
p=loaded+['tapkey w0','wait 390','shot bank28.png','wait 800']
for i in range(32):
    p+=['tap OCT-','tap EDIT','tap FX','tapkey w0','turn SELECT 1','tap HOME','expect sound28 0',
        'tap OCT-','tap GLO','turn K1 2','tap HOME','tap HOME','expect page 0',
        'expect group_pad 0','expect ram28 0','expect capC 44100','expect consistent 1']
p+=['wait 1400','expect padmask 0','expect voices 0','expect hq28 0','expect bpm 152',crc(x)]
run('rush28',p,{'TAKT_TEST_DROP':'1'})
print('PASS: Local off, reconnect in Lab, disconnect in CUT, rapid controls and dropped jobs')
# Repeated REC on an already buffered clip should not seek on the USB
# drive again, clear its waveform or restart an unfinished FAT read.
slow={'FM1B_HOST_USB_BLOCK_US':'2500','FM1B_HOST_USB_CMD_US':'1500'}
a=tone(88200,f=320)
b=tone(88200,f=730)
p=fixture('repeat28',{'Low.wav':wav(a),'High.wav':wav(b)})+[
    'wait 1850','expect cue_open 0','expect buffered14 88200','tap REC','wait 65',
    'expect cue_open 0','expect cue 1','expect buffered14 88200','tap ENV','expect sound28 1']
p+=['tap REC','wait 45','expect cue_open 0','expect buffered14 88200','expect cue 1']*5
p+=['turn SELECT 1','wait 230','expect cue_open 1','tap REC','wait 1800','expect cue_open 0',
    'tap REC','wait 100','expect cue_open 0','wav cached28.wav','wait 350','wavstop',
    'tap HOME','tap EDIT','tap SEQ','wait 1900','expect loop28 1','tap REC','wait 80',
    'expect cue_open 0','expect loop28 1','expect stalls14 0','tap HOME','expect cue 0']
run('repeat28',p,slow)
signal=readwav('cached28.wav')[:,0]
peak=np.argmax(abs(np.fft.rfft(signal*np.hanning(len(signal)),44100)))
assert abs(peak-730)<=1,peak
print('PASS: cached retrigger, no re-open on slow USB, new selection frequency',peak)
