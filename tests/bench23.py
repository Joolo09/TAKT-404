# SPDX-License-Identifier: MPL-2.0
"""Paired process CPU times. Use binaries from meter23.py without --check."""
from pathlib import Path
import json,re,subprocess,sys,statistics as st
out=Path('build/host')
start='wait 900\nmaster 4096\nusbdrive build/host/cal.img\ntap SEL\ntap SEL\nwait 500\ntap SEL\nwait 500\nexpect loaded 42000\ntapkey b1\n'
notes=''.join('midi TRS 90 %02x 48\n'%n for n in (48,55,60,64,67,72))
def run(exe,setup,n,v):
 p=out/'time23.txt'
 p.write_text(start+setup+'wait 300\nexpect voices %d\ntime23 %d %d\n'%(n,v,n))
 r=subprocess.run([exe,p,out],capture_output=True,text=True,check=True)
 return float(re.search('TIME23 ([.0-9]+)',r.stdout)[1])
stats={}
for name,setup,n,v in [('idle','',0,4096),('solo','tapkey w0\n',1,4096),('six',notes,6,4096),('mute',notes+'wait 150\ntapkey b7\n',6,4096),('master0',notes,6,0)]:
 times=[[],[]]
 for i in range(12):
  for j in (i%2,1-i%2):
   t=run(sys.argv[1+j],setup,n,v)
   if i: times[j].append(t)
 a,b=map(st.median,times)
 print('%s %.3f -> %.3f ms, %.2f%% less CPU time'%(name,a,b,100*(1-b/a)),flush=True)
 stats[name]=times
print(json.dumps(stats))
