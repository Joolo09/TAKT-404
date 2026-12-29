# SPDX-License-Identifier: MPL-2.0
"""Optional A/B from a local recording via FFmpeg and actual host pad hits.
Run after --host from Takt28 with an audio file and optional start in seconds.
The combined WAV only concatenates host PCM and spacing. No gain processing.
"""
import argparse
from support28 import *

parser=argparse.ArgumentParser()
parser.add_argument('source',type=Path)
parser.add_argument('--start',type=float,default=0.)
a=parser.parse_args()
raw=subprocess.check_output(['ffmpeg','-v','error','-i',a.source,'-ss',str(a.start),
    '-t','2','-f','s16le','-ac','2','-ar','44100','-'])
x=np.frombuffer(raw,'<i2').reshape(-1,2)
assert len(x)==88200,'Choose a segment with two full seconds of audio'
boot=fixture('listen28',{'Take.wav':wav(x)})
audio=[]
for name,wide,tune,hq in [('split',False,0,False),('wide',True,0,False),
                          ('classic',True,12,False),('filtered',True,12,True)]:
    controls=boot+(['tap LFO','tap OCT+','tap SEL','expect capA 88200'] if wide else [])
    controls+=['tap SEL','wait 2500','expect pad 0']
    if wide:controls+=['expect loaded 88200','expect rate 44100',crc(x.mean(axis=1))]
    else:controls+=['expect loaded 44100','expect rate 22050']
    if hq:controls+=['tap OCT-','tap EDIT','tap FX','tap HOME']
    if tune:controls+=['turn K1 12']
    take=name+'28.wav'
    controls+=['master 3680','turn K2 26',f'expect tune {tune}',f'expect hq28 {int(hq)}','wait 150',
         'wav '+take,'tapkey w0','wait '+('1110' if tune else '2110'),'wavstop','expect voices 0']
    run('listen28_'+name,controls)
    z=readwav(take)
    assert np.abs(z).max()<1
    print(name,'peak dBFS',round(20*np.log10(max(1.e-9,abs(z).max())),2),
       'RMS dBFS',round(10*np.log10(max(1.e-18,np.mean(z*z))),2))
    audio.append(z)
def join(pair):
    return np.concatenate([pair[0],np.zeros((8820,2)),pair[1]])
ab=np.concatenate([join(audio[:2]),np.zeros((26460,2)),join(audio[2:])])
(OUT/'Listen-28.wav').write_bytes(wav(ab*32768))
print('take starts (s)',[0,round(len(audio[0])/44100+.2,3),
    round(len(join(audio[:2]))/44100+.6,3),round((len(ab)-len(audio[-1]))/44100,3)])
