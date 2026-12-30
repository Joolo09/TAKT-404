# SPDX-License-Identifier: MPL-2.0
"""From Takt24, run after host build. Use the bundled POCKET 90 kit."""
from pathlib import Path
import subprocess,sys
out=Path('build/host')
host=out/'takt-404_host'
kit=Path(sys.argv[1]) if len(sys.argv)>1 else Path('../Pocket90')
project={'TAKT404':{'P30A.TKT':(kit/'TAKT404/P30A.TKT').read_bytes()}}
sounds={p.name:p.read_bytes() for p in sorted((kit/'WAV').glob('*.wav'),reverse=True)}
assert len(sounds)==16
def fixture(name,files,full=False):
    ns={}
    exec(Path("tests/fixture.py").read_text().split("tree=")[0],ns)
    ns['folder'](files)
    if full:
        for i in range(ns['next_c']+40,70000):
            ns['put'](ns['fat']+4*i,'I',0xffffff7)
    with (out/(name+'.img')).open('wb') as f:
        f.write(ns['data'][:ns['start']+512*ns['next_c']])
        f.truncate(len(ns['data']))
def run(name,script):
    p=out/(name+'.txt')
    p.write_text(script)
    subprocess.run([host,p,out],check=True)
fixture('kit24',{**sounds,**project})
run('import24',Path('tests/kit24.txt').read_text())
fixture('out',project)
script=Path('tests/export24.txt').read_text()
run('render24',script)
subprocess.run([sys.executable,'tests/verify24.py'],check=True)
for files in [
    {'01.wav':sounds['01-Kick.wav'],'02.wav':sounds['02-Snare.wav'],'03.wav':b'RIFF'},
    {**sounds,'17.wav':sounds['01-Kick.wav']}]:
    fixture('fail24',files)
    run('fail24',f"""wait 960
usbdrive build/host/fail24.img
tap SEL
tap SEL
wait 800
expect count {len(files)}
tap FX
tap FX
wait 1800
expect page 10
expect loaded 0
expect used 0
expect dirty 0
expect consistent 1
tap HOME
turn PRESET 1
expect loaded 0
expect used 0
""")
fixture('full24',project,True)
run('full24',script.split('tap PLAY\ntap PLAY')[0].replace('out.img','full24.img').replace('shot export.png','wait 100')+'''tap HOME
tap PLAY
wait 300
expect seq 1
tap PLAY
expect seq 0
expect consistent 1
''')
d=(out/'full24.img').read_bytes()
assert b'MIX001  WAV' not in d and b'MIX001  TMP' not in d
assert project['TAKT404']['P30A.TKT'] in d
print('PASS: import, reload, pitch, WAV, cancel confirmation, rollback, >16, full disk')
