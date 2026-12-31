# SPDX-License-Identifier: MPL-2.0
from support28 import *
import time
boot=fixture('soak32',{'Loop.wav':wav(tone(42000))})+['tap SEL','wait 1000','expect loaded 42000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000','tap FX','spin ALGO 39','expect mfx 39','tap OCT+','turn ALGO 3','tap OCT+','tap EDIT','tap OCT+','tap EDIT','expect post 7','tap OCT+']
s=boot+[f'midi TRS 90 {60+j:02x} 3f' for j in range(6)]+['wait 100','expect voices 6']
for j in range(30):
    s+=['wait 60000','expect voices 6','expect consistent 1','expect post 7']
s+=['midi TRS B0 78 00','wait 200','expect voices 0']
p=OUT/'soak32.txt'
p.write_text('\n'.join(s)+'\n')
rss=[]
with (OUT/'soak32.log').open('w') as f:
    proc=subprocess.Popen([HOST,p,OUT],stdout=f,stderr=f)
    while proc.poll() is None:
        try:rss.append(int(Path(f'/proc/{proc.pid}/statm').read_text().split()[1])*os.sysconf('SC_PAGE_SIZE'))
        except (OSError,IndexError):pass
        time.sleep(.25)
assert proc.returncode==0
print((OUT/'soak32.log').read_text()[-160:])
print('RSS bytes from second 2: min, max, final',min(rss[8:]),max(rss[8:]),rss[-1])
