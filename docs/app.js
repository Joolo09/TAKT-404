const $=q=>document.querySelector(q),demo=$('#demo'),play=$('#play'),voice=$('#voice'),statusLine=$('#status');
const digest='57d263304e9cb4b6b99de83347f8a4e79286292bb16d9a4e6dd43d24dd326a4f';
$('#hash').textContent=digest;
$('#download').onclick=async function(){
 this.disabled=true;statusLine.textContent='Checking package…';
 try{
 const r=await fetch('TAKT-404-Alpha31.fwsc'),data=await r.arrayBuffer();
 const sha=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',data)),b=>b.toString(16).padStart(2,'0')).join('');
 if(!r.ok||sha!==digest)throw Error();
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data]));a.download='TAKT-404-Alpha31.fwsc';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000);
 statusLine.textContent='SHA-256 verified · Download requested';
 }catch{statusLine.textContent='Verification failed. Retry over HTTPS or use the USB kit.'}finally{this.disabled=false}
};
const keys='1234qwerasdfzxcv',names='Tom Snap Ride Reese Knock 808 Rim Dust Shaker Bass Open Clap Kick Snare Closed Sub'.split(' ');
const order=[13,14,15,16,5,8,9,10,11,12,7,6,1,2,3,4];
const pads=[],lights=[],sounds=[],timers=[];
let level=0;
function hit(i){
 clearTimeout(timers[i]);pads[i].classList.add('hit');level=1;
 voice.textContent=names[i].toUpperCase();
 timers[i]=setTimeout(()=>pads[i].classList.remove('hit'),170);
 const a=sounds[i];a.currentTime=0;a.play().catch(()=>$('#caption').textContent='Audio unavailable. Check your sound settings.');
}
order.forEach((v,i)=>{
 const b=document.createElement('button');b.innerHTML='<small>'+keys[i].toUpperCase()+'</small>'+names[i];b.onclick=()=>hit(i);
 sounds.push(new Audio('sounds/'+String(v).padStart(2,'0')+'.wav'));pads.push(b);$('.pads').append(b);
 const led=document.createElement('span');lights.push(led);$('.rail').append(led)
});
document.addEventListener('keydown',e=>{if(!e.metaKey&&!e.ctrlKey&&!e.altKey&&!e.repeat&&keys.includes(e.key.toLowerCase())&&e.key.length===1)hit(keys.indexOf(e.key.toLowerCase()))});
play.onclick=()=>demo.paused?demo.play().catch(()=>$('#caption').textContent='Unable to play the preview.'):demo.pause();
function sync(){play.innerHTML=demo.paused?'<b>▶</b> Play demo':'<b>Ⅱ</b> Pause demo';voice.textContent=demo.paused?'KIT 01':'DEMO'}
demo.onplay=demo.onpause=demo.onended=sync;
const ctx=$('canvas').getContext('2d'),reduce=matchMedia('(prefers-reduced-motion: reduce)');
let last=-1,frame=0;
function draw(t){
 const step=demo.paused?-1:Math.floor(demo.currentTime*6)%16;
 if(step!==last){if(last>=0)lights[last].classList.remove('on');if(step>=0)lights[step].classList.add('on');last=step}
 if(t-frame>33||!frame){frame=t;ctx.clearRect(0,0,680,128);ctx.fillStyle='#ff6838';
 const phase=reduce.matches?0:t*.002;
 for(let i=0;i<85;i++){const a=i/85,h=3+Math.abs(Math.sin(i*1.78)*Math.sin(i*.27+phase)*Math.cos(i*.09-phase))*(demo.paused?64+level*56:119);
 ctx.fillRect(i*8,(128-h)/2,5,h)}
 level*=.85}
 requestAnimationFrame(draw)
}draw(0);
const slides=[['Piano Roll','grid29','White 1 · Press REC and play a chord. Release the last key to advance one step.'],['FX Keys','dj29','White 2 · Choose an effect with keys 1–10. ENV switches between Hold and Latch.'],['Samples','files29','White 5 · Browse a FAT32 drive. Choose a pad with a white key, then press SEL to load a WAV.'],['System','sys31','White 11 · Adjust brightness and startup preferences. Stop playback and press SAVE to keep them.'],['Menu','menu31','Turn SELECT and press SEL, or use white keys 1–12. HOME returns to the previous screen.']];
slides.forEach(([name,file,tip],i)=>{const b=document.createElement('button');b.textContent=name;$('#tabs').append(b);b.onclick=()=>{for(const t of $('#tabs').children)t.setAttribute('aria-pressed',String(t===b));$('#screen').src=file+'.png';$('#screen').alt=name+' on the FM-1 simulator';$('#tip').textContent=tip};if(!i)b.click();else b.setAttribute('aria-pressed','false')});
