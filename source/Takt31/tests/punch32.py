# SPDX-License-Identifier: MPL-2.0
from support28 import *
y=tone(42000,44100,147,20500)
y[5500:13500]=0
a=fixture('punch32',{'Test.wav':wav(y)})+['tap SEL','wait 1000','master 1800','tap FX','tapkey b0','tap EDIT','expect fxon 0']
def take(depth):
    cmd=['tap ARP','tap ENV'] if depth else ['wait 160']
    run('punch32',a+cmd+[f'expect punch32 {depth}','wav punch32.wav','midi TRS 90 3c 60','wait 900','wavstop'])
    return readwav('punch32.wav')[:,0]
dry=take(0)
wet=take(65)
assert np.max(abs(wet))<.88
assert np.max(abs(wet-dry))>.005
print('Punch peak difference',np.max(abs(wet-dry)))
