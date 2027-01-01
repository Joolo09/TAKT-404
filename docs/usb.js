// SPDX-License-Identifier: MPL-2.0
import {Updater,IS_MVAVE_LOADER} from './fm1ota.js';
import {logicalImage,productOf,checkUfw,sha256hex,ufwEntries} from './fm1pkg.js';
const product='FM-1_90100', loader=id=>/^ota-/i.test(id.model);
const text={
 ready:['Connect to check your FM-1. Writing requires a separate confirmation.','Подключись для проверки FM-1. Запись потребует отдельного подтверждения.'],
 unsupported:['Open this HTTPS page in desktop Chrome or Edge with Web MIDI enabled.','Открой эту HTTPS-страницу в Chrome или Edge на компьютере с поддержкой Web MIDI.'],
 denied:['MIDI permission denied. Allow SysEx in site settings.','Нет доступа к MIDI. Разреши SysEx в настройках сайта.'],
 checking:['Checking Alpha 34 and USB MIDI…','Проверяю Alpha 34 и USB MIDI…'],
 bad:['Firmware verification failed. Nothing written.','Проверка прошивки не пройдена. Запись не начата.'],
 found:['Device detected','Устройство найдено'],
 recovery:['Update loader detected. Resume only an interrupted Alpha 34 install.','Найден загрузчик. Продолжай только прерванную установку Alpha 34.'],
 notfound:['FM-1 not found. Check the USB data cable, MIDI mode and other apps.','FM-1 не найден. Проверь USB-кабель, режим MIDI и закрой другие MIDI-программы.'],
 changed:['Device changed. Reconnect and verify it again.','Устройство изменилось. Подключи его заново.'],
 model:['Incompatible device. Nothing written.','Устройство несовместимо. Запись не начата.'],
 open:['M-VAVE Open firmware detected. Restore stock firmware using the vendor tools first.','Обнаружена M-VAVE Open. Сначала восстанови заводскую прошивку средствами производителя.'],
 foreign:['Incompatible loader. Restore stock firmware first.','Несовместимый загрузчик. Сначала восстанови заводскую прошивку.'],
 start:['Starting update…','Запускаю обновление…'],
 verify:['Device checking package…','Прибор проверяет пакет…'],
 loader:['Waiting for the USB loader…','Ожидаю загрузчик USB…'],
 write:['Writing firmware','Запись прошивки'],
 reboot:['Waiting for FM-1 to restart…','Ожидаю перезапуск FM-1…'],
 done:['Installed and verified','Установка подтверждена'],
 mismatch:['Unexpected version after restart. Check the device.','После перезапуска версия не совпала. Проверь прибор.'],
 failed:['Installation not confirmed. Check USB and device status before retrying.','Установка не подтверждена. Перед повтором проверь USB и состояние прибора.']
};
const connect=$('#connect'),confirmBox=$('#confirm'),ack=$('#ack'),flash=$('#flash'),bar=$('progress');
let prepared=null,state='ready',detail='';
function show(key=state,info=detail){
 state=key;detail=info;
 $('#message').textContent=tr(...text[key])+(info?' · '+info:'');
 flash.textContent=prepared?.resume?tr('Resume Alpha 34','Продолжить Alpha 34'):tr('Install Alpha 34','Установить Alpha 34');
}
function reset(key,info=''){
 prepared=null;ack.checked=false;flash.disabled=true;confirmBox.hidden=true;connect.hidden=false;
 connect.disabled=key==='unsupported';show(key,info);
}
function lock(v){
 busy=v;play.disabled=v;$('#cancel').disabled=v;connect.disabled=v;ack.disabled=v;
 if(v)demo.pause();
}
function fail(code){throw Object.assign(new Error(code),{code})}
async function package31(){
 try{
  const res=await fetch('TAKT-404-Alpha34.fwsc',{cache:'no-store'});
  const data=new Uint8Array(await res.arrayBuffer());
  if(!res.ok||await sha256hex(data)!==digest||productOf(data)!==product)fail('bad');
  const img=logicalImage(data);checkUfw(img);return img;
 }catch{fail('bad')}
}
async function identify(up){
 const d=await up.findAny(()=>true);
 if(!d)fail('notfound');
 d.link.close();
 if(IS_MVAVE_LOADER(d.id))fail('foreign');
 if(d.id.open)fail('open');
 if(d.id.model!=='FM-1'&&!loader(d.id))fail('model');
 return {name:d.name,id:d.id.text,resume:loader(d.id)};
}
function report(e){
 reset(Object.hasOwn(text,e.code)?e.code:'failed',e.detail||e.code||'');
}
connect.onclick=async()=>{
 if(busy)return;
 lock(true);bar.value=0;show('checking','');
 try{
  const access=await navigator.requestMIDIAccess({sysex:true}).catch(()=>fail('denied'));
  const image=await package31(),up=new Updater(access);
  up.setNames(['TAKT-404']);
  const dev=await identify(up);
  prepared={...dev,up,image};connect.hidden=true;confirmBox.hidden=false;
  show(dev.resume?'recovery':'found',dev.id+' / '+dev.name);
 }catch(e){report(e)}finally{lock(false)}
};
ack.onchange=()=>flash.disabled=busy||!ack.checked;
$('#cancel').onclick=()=>reset('ready');
window.addEventListener('beforeunload',event=>{
 if(busy){event.preventDefault();event.returnValue=''}
});
flash.onclick=async()=>{
 if(busy||!prepared||!ack.checked)return;
 const {up,image,id,name,resume}=prepared;
 let screenLock;
 lock(true);flash.disabled=true;show('checking','');
 try{
  const check=await identify(up);
  if(check.name!==name||check.id!==id||check.resume!==resume)fail('changed');
  try { screenLock=await navigator.wakeLock?.request('screen'); } catch {}
  const entries=ufwEntries(image),size=entries[0].len;
  const step=(key,n,bytes,pct)=>{
   if(key==='mode')return;
   if(key==='verify')bar.value=Math.min(9,bytes*9/(2016+entries[100].len));
   if(key==='loader')bar.value=10;
   if(key==='write')bar.value=Math.min(99,10+.89*(pct??100*bytes/(2*size-0x4000+1056)));
   if(key==='reboot')bar.value=99;
   if(key!=='done'&&text[key])show(key,key==='write'?Math.floor(bar.value)+'%':'');
  };
  if(resume){if(!await up.resume(image,step,product))fail('failed')}
  else await up.install(image,product,step);
  bar.value=100;reset('done',product);
 }catch(e){report(e)}finally{lock(false);screenLock?.release().catch(()=>{});}
};
document.addEventListener('languagechange31',()=>show());
reset(isSecureContext&&navigator.requestMIDIAccess?'ready':'unsupported');
