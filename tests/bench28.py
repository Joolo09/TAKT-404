# SPDX-License-Identifier: MPL-2.0
"""Time the host render callback on identical input in two local source trees.
Run from the application with --ref ../Takt27 --base ../base. No base changes.
"""
from pathlib import Path
import argparse, os, re, statistics, subprocess, sys, tempfile
from support28 import *

def measured(source,folder,base):
    # Instrument a private copy of the host backend and substitute this ONE
    # translation unit in the normal --host build with identical compiler flags.
    backend=base/'host/plat_host.c'
    orig=backend.read_text()
    pattern='    app_render(blk, APP_BLOCK, uac_full ? 4096u : APP_GAIN(master));'
    assert orig.count(pattern)==1
    # CPU time excludes time descheduled on a shared test runner.
    orig=orig.replace('clock_gettime(CLOCK_MONOTONIC, &t);','clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);')
    assert 'clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);' in orig
    instrumented=orig.replace('static double audio_due_ms,','static unsigned samples28; static double elapsed28;\nstatic double audio_due_ms,')
    instrumented=instrumented.replace(pattern,'''    double enter28=now_ns();
'''+pattern+'''
    double exit28=now_ns();
    if (now_ms>=4000 && samples28<441000) {
        samples28+=APP_BLOCK; elapsed28+=exit28-enter28;
    }''')
    instrumented=instrumented.replace('    printf("host: %u ms simulated,',r'''    printf("BENCH %.0f %u\n",elapsed28,samples28);
    printf("host: %u ms simulated,''')
    assert instrumented.count('BENCH %.0f')==1
    (folder/'backend.c').write_text(instrumented)
    cc=folder/'benchcc'
    cc.write_text(f'''#!{sys.executable}
import os,sys
from pathlib import Path
args=[str(Path(__file__).with_name("backend.c")) if Path(a).name=="plat_host.c" else a for a in sys.argv[1:]]
os.execvp("cc",["cc",*args,"-I{backend.parent}"])
''')
    cc.chmod(0o755)
    (folder/"base").symlink_to(base,target_is_directory=True)
    app=folder/'app'
    app.mkdir()
    for path in source.iterdir():
        if path.is_file() and path.name!='.git':
            (app/path.name).write_bytes(path.read_bytes())
    subprocess.run([sys.executable,base/'tools/build.py',app,'--host'],check=True,
        env={**os.environ,'CC':str(cc)},stdout=subprocess.DEVNULL)
    return app/'build/host/takt-404_host'

def measure(binary,script,temp):
    out=subprocess.run([binary,script,temp],capture_output=True,timeout=60,text=True)
    assert not out.returncode,(out.stdout[-600:],out.stderr[-400:])
    result=re.search(r'BENCH (\d+) (\d+)',out.stdout)
    assert result,out.stdout[-600:]
    ns,frames=map(int,result.groups())
    assert 441000<=frames<441000+128,frames
    return ns*441000/frames/1e6

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--base',default='../base',type=Path)
    p.add_argument('--ref',default='../Takt27',type=Path)
    p.add_argument('--runs',default=17,type=int)
    p.add_argument('--hq',action='store_true')
    a=p.parse_args()
    OUT.mkdir(exist_ok=True,parents=True)
    with tempfile.TemporaryDirectory() as d:
        parent=Path(d)
        bins=[]
        for i,source in enumerate([a.ref.resolve(),Path.cwd()]):
            folder=parent/str(i)
            folder.mkdir()
            bins.append(measured(source,folder,a.base.resolve()))
        boot=fixture('bench28',{'Loop.wav':wav(tone(42000))})+['tap SEL','wait 1000','expect loaded 42000',
            'tapkey b1','tap ENV','spin K3 100','tap HOME','master 2000']
        cases=[(1,60,False),(6,60,False),(6,67,False)]
        if a.hq: cases.extend([(1,72,True),(6,72,True)])
        for voices,note,hq in cases:
            scripts=[]
            for i in range(2):
                control=['tap OCT-','tap EDIT','turn K4 1','expect hq28 1','tap HOME'] if hq and i else []
                actions=boot+control+[f'midi TRS 90 {note:02x} 3f']*voices+['wait 100',f'expect voices {voices}',
                   'wait 12000',f'expect voices {voices}','expect consistent 1']
                script=parent/f'run{i}.txt'
                script.write_text('\n'.join(actions+['']))
                scripts.append(script)
            results=[[],[]]
            for k in range(-1,a.runs):
                for i in ([0,1] if k%2 else [1,0]):
                    value=measure(bins[i],scripts[i],parent)
                    if k>=0:results[i].append(value)
            t0,t1=map(statistics.median,results)
            print(f'v={voices} pitch={note-60:+d} HQ={int(hq)} n={a.runs} before/after CPU ms per 10s: {t0:.3f} {t1:.3f}, time change {100*(t1/t0-1):+.1f}%',flush=True)
            print('IQR ms:',np.percentile(results,[25,75],axis=1).round(3).T.tolist(),flush=True)
