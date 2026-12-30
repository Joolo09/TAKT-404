# SPDX-License-Identifier: MPL-2.0
"""Build a test-only simulator in a temporary directory. Does not edit the application."""
from pathlib import Path
import tempfile,subprocess,sys,shutil
src=Path(sys.argv[1]).resolve()
dst=Path(sys.argv[2]).resolve()
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'app'
 (Path(d)/'base').symlink_to(src.parent/'base',target_is_directory=True)
 shutil.copytree(src,p,ignore=shutil.ignore_patterns('build','.git','__pycache__'))
 def change(name,a,b):
  f=p/name
  s=f.read_text()
  assert s.count(a)==1,(name,a)
  f.write_text(s.replace(a,b))
 change('controls.inc','    if (!strcmp(cmd,"pressure14"))',r'''
    if (!strcmp(cmd,"time23")) {
        int32_t pcm[APP_BLOCK*2];
        unsigned vol=atoi(a), expected=atoi(b);
        for (int j=0;j<20;j++) app_render(pcm,APP_BLOCK,vol);
        if (voices_on!=expected) abort();
        clock_t start=clock();
        for (int j=0;j<3446;j++) app_render(pcm,APP_BLOCK,vol);
        double ms=1000.*(clock()-start)/CLOCKS_PER_SEC;
        if (voices_on!=expected) abort();
        printf("TIME23 %.4f %d\n",ms,pcm[40]);
        return 1;
    }
    if (!strcmp(cmd,"pressure14"))''')
 if '--against' in sys.argv:
  old=(Path(sys.argv[sys.argv.index('--against')+1])/'audio.inc').read_text()
  ref=old[old.index('static void voice_block('):old.index('static int cue_sample(')].replace('voice_block(', 'ref23(')
  extra=Path(__file__).with_name('diff23.inc').read_text()
  change('audio.inc','static int cue_sample(',ref+extra+'\nstatic int cue_sample(')
  change('controls.inc','    if (!strcmp(cmd,"time23"))', '    if (!strcmp(cmd,"compare23")) {compare23();return 1;}\n    if (!strcmp(cmd,"time23"))')
 if '--check' in sys.argv:
  change('audio.inc','void app_render(',r'''
static void check23(float v, const char *name) {
    union { float x; uint32_t bits; } value={.x=v};
    unsigned m=value.bits&0x7fffffffu;
    if (m>=0x7f800000u || (m && m<0x800000u)) {
        fprintf(stderr,"FLOAT23 %s %08x\n",name,value.bits);
        exit(23);
    }
}
void app_render(''')
  change('audio.inc','            if (fm_fabsf(left) > peak)',r'''
            check23(left,"left");check23(right,"right");
            check23(cue_level,"cue_level");check23(padGain17,"padGain");
            for (int z=0;z<LANES;z++) {
                check23(lp_t[z],"filter");check23(gain_t[z],"gain");
                check23(lfo_t[z],"lfo");check23(declick[z],"declick");
            }
            for (unsigned z=0;z<count;z++) {
                VoiceT *q=voices+batch.ids[z];
                check23(stems[batch.ids[z]][i],"stem");
                check23(q->amp,"amp");check23(q->pos,"pos");
                check23(q->level,"level");check23(q->step,"step");
            }
            if (fm_fabsf(left) > peak)''')
 subprocess.run([sys.executable,src.parent/'base/tools/build.py',p,'--host'],check=True)
 shutil.copy2(p/'build/host/takt-404_host',dst)
