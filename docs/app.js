let lang='en',selected=0,busy=false;
const tr=(a,b)=>lang==='ru'?b:a;
const $=q=>document.querySelector(q),demo=$('#demo'),play=$('#play'),voice=$('#voice'),statusLine=$('#status');
const digest='49349d0bd62905a9d58f6599a356d160f837ea32b1d03c64f5a73e0a67f81dbf';
$('#hash').textContent=digest;
$('#download').onclick=async function(){
 this.disabled=true;statusLine.textContent=tr('Checking package…','Проверка файла…');
 try{
 const r=await fetch('TAKT-404-Alpha34.fwsc'),data=await r.arrayBuffer();
 const sha=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',data)),b=>b.toString(16).padStart(2,'0')).join('');
 if(!r.ok||sha!==digest)throw Error();
 const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([data]));a.download='TAKT-404-Alpha34.fwsc';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000);
 statusLine.textContent=tr('SHA-256 verified · Download requested','SHA-256 совпадает · Загрузка запрошена');
 }catch{statusLine.textContent=tr('Verification failed. Retry over HTTPS or use the USB kit.','Проверка не удалась. Используй HTTPS или USB-комплект.')}finally{this.disabled=false}
};
const keys='1234qwerasdfzxcv',names='Tom Snap Ride Reese Knock 808 Rim Dust Shaker Bass Open Clap Kick Snare Closed Sub'.split(' ');
const order=[13,14,15,16,5,8,9,10,11,12,7,6,1,2,3,4];
const pads=[],lights=[],sounds=[],timers=[];
let level=0;
function hit(i){
 if(busy)return;
 clearTimeout(timers[i]);pads[i].classList.add('hit');level=1;
 voice.textContent=names[i].toUpperCase();
 timers[i]=setTimeout(()=>pads[i].classList.remove('hit'),170);
 const a=sounds[i];a.currentTime=0;a.play().catch(()=>$('#caption').textContent=tr('Audio unavailable. Check your sound settings.','Проверь настройки звука.'));
}
order.forEach((v,i)=>{
 const b=document.createElement('button');b.innerHTML='<small>'+keys[i].toUpperCase()+'</small>'+names[i];b.onclick=()=>hit(i);
 sounds.push(new Audio('sounds/'+String(v).padStart(2,'0')+'.wav'));pads.push(b);$('.pads').append(b);
 const led=document.createElement('span');lights.push(led);$('.rail').append(led)
});
document.addEventListener('keydown',e=>{if(!e.metaKey&&!e.ctrlKey&&!e.altKey&&!e.repeat&&keys.includes(e.code.replace(/^(Digit|Key)/,'').toLowerCase())&&e.key.length===1)hit(keys.indexOf(e.code.replace(/^(Digit|Key)/,'').toLowerCase()))});
play.onclick=()=>demo.paused?demo.play().catch(()=>$('#caption').textContent=tr('Unable to play the preview.','Ошибка воспроизведения.')):demo.pause();
function sync(){play.innerHTML=demo.paused?tr('<b>▶</b> Play demo','<b>▶</b> Демо'):tr('<b>Ⅱ</b> Pause demo','<b>Ⅱ</b> Пауза');voice.textContent=demo.paused?'KIT 01':'DEMO'}
demo.onplay=demo.onpause=demo.onended=sync;
const ctx=$('canvas').getContext('2d'),reduce=matchMedia('(prefers-reduced-motion: reduce)');
let last=-1,frame=0;
function draw(t){
 const step=demo.paused?-1:Math.floor(demo.currentTime*6)%16;
 if(step!==last){if(last>=0)lights[last].classList.remove('on');if(step>=0)lights[step].classList.add('on');last=step}
 if(t-frame>33||!frame){frame=t;ctx.clearRect(0,0,680,128);ctx.fillStyle='#fff';
 const phase=reduce.matches?0:t*.002;
 for(let i=0;i<85;i++){const a=i/85,h=3+Math.abs(Math.sin(i*1.78)*Math.sin(i*.27+phase)*Math.cos(i*.09-phase))*(demo.paused?64+level*56:119);
 ctx.fillRect(i*8,(128-h)/2,5,h)}
 level*=.85}
 requestAnimationFrame(draw)
}draw(0);
const slides=[['Piano Roll','grid29','White 1 · Press REC and play a chord. Release the last key to advance one step.'],['FX Keys','dj29','White 2 · Choose an effect with keys 1–10. ENV switches between Hold and Latch.'],['Samples','files29','White 5 · Browse a FAT32 drive. Choose a pad with a white key, then press SEL to load a WAV.'],['System','sys31','White 11 · Adjust brightness and startup preferences. Stop playback and press SAVE to keep them.'],['Menu','menu31','Turn SELECT and press SEL, or use white keys 1–15. HOME returns to the previous screen.']];
const ruSlides=[
['Пианоролл','Белая 1 · Нажми REC и сыграй аккорд. Отпусти последнюю клавишу для перехода к следующему шагу.'],
['Эффекты','Белая 2 · Выбирай эффект клавишами 1–10. ENV переключает удержание и фиксацию.'],
['Семплы','Белая 5 · Выбери WAV на флешке FAT32, нажми белую клавишу нужного пэда и SEL для загрузки.'],
['Система','Белая 11 · Настрой яркость и стартовый экран. Останови воспроизведение и нажми SAVE.'],
['Меню','Вращай SELECT и нажми SEL или используй белые клавиши 1–15. HOME возвращает назад.']];
function selectSlide(i){
 selected=i;
 for(const [j,t] of Array.from($('#tabs').children).entries()){
  t.textContent=tr(slides[j][0],ruSlides[j][0]);t.setAttribute('aria-pressed',j===i);
 }
 $('#screen').src=slides[i][1]+'.png';
 $('#screen').alt=tr(slides[i][0],ruSlides[i][0])+' / FM-1';
 $('#tip').textContent=tr(slides[i][2],ruSlides[i][1]);
}
slides.forEach((_,i)=>{const b=document.createElement('button');$('#tabs').append(b);b.onclick=()=>selectSlide(i)});
const tutorial = $('#tutorial');
if (tutorial) {
 tutorial.onplay = () => demo.pause();
 demo.addEventListener('play', () => tutorial.pause());
 document.addEventListener('languagechange31', () => {
  const src = 'marching-' + lang + '.mp4';
  if (tutorial.getAttribute('src') === src) return;
  const time = tutorial.currentTime, resume = !tutorial.paused;
  tutorial.onloadedmetadata = () => {
   if (time) tutorial.currentTime = time;
   if (resume) tutorial.play().catch(() => {});
  };
  tutorial.src = src;
 });
}
function language(l){
 lang=l; document.documentElement.lang=l;
 for(const el of document.querySelectorAll('[data-ru]')){
  el.dataset.en??=el.textContent;el.textContent=tr(el.dataset.en,el.dataset.ru)
 }
 for(const v of ['ru','en'])$('#'+v).setAttribute('aria-pressed',l===v);
 sync();selectSlide(selected);statusLine.textContent='';
 $('#message').textContent=tr('Web MIDI requires HTTPS. Open the online installer in Chrome or Edge.','Для Web MIDI нужен HTTPS. Открой онлайн-установщик в Chrome или Edge.');
 document.dispatchEvent(new Event('languagechange31'));
 try{localStorage.setItem('taktLanguage',l)}catch{}
}
$('#en').onclick=()=>language('en');$('#ru').onclick=()=>language('ru');
let preferred=new URLSearchParams(location.search).get('lang');try{preferred??=localStorage.getItem('taktLanguage')}catch{}
language(preferred==='ru'||(!preferred&&navigator.language.startsWith('ru'))?'ru':'en');
