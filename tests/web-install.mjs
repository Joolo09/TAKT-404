// SPDX-License-Identifier: MPL-2.0
// Uses the fm1-base mock ports, without running its standalone tests.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {pack7} from '../docs/fm1ota.js';
const source=fs.readFileSync('source/base/tests/installer_ports_test.mjs','utf8');
const {Dev,port,midi}=Function('pack7',source.slice(source.indexOf('const HS ='),source.indexOf('// 1. a port')).replace(/^const image = .*$/m,'')+';return {Dev,port,midi}')(pack7);
const a=port('TAKT-404'),b=port('ota-FM-1'),c=port('TAKT-404');
const dev=new Dev(a,'FM-1_7010300',[[b,'ota-FM-1_1'],[c,'FM-1_90100']]);
const els={};
globalThis.$=s=>els[s]??={};
Object.assign(globalThis,{isSecureContext:true,window:new EventTarget(),document:new EventTarget(),busy:false,play:{},demo:{pause(){}},tr:x=>x,digest:fs.readFileSync('docs/SHA256SUMS','utf8').split(' ')[0]});
navigator.requestMIDIAccess=async opts=>{assert.equal(opts.sysex,true);return midi([a,b,c])};
const data=fs.readFileSync('docs/TAKT-404-Alpha34.fwsc');
let corrupt=true;
globalThis.fetch=async()=>new Response(corrupt?data.subarray(0,2000):data);
await import('../docs/usb.js');
await $('#connect').onclick();
assert.match($('#message').textContent,/verification failed/);
assert.equal(dev.asked,0);
corrupt=false;
await $('#connect').onclick();
assert.match($('#message').textContent,/Device detected/);
assert.equal($('#flash').disabled,true);
await $('#flash').onclick();assert.equal(dev.plan.length,2);
$('#ack').checked=true;$('#ack').onchange();await $('#flash').onclick();
console.log($('#message').textContent);
assert.equal($('progress').value,100);
assert.equal(dev.plan.length,0);
