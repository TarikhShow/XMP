'use strict';
// Actual Win32 header emitter -> actual named pipe. NOT engine or GTA acceptance.
const {Bridge}=require('../launcher/services/bridge.cjs');
const {spawn}=require('node:child_process'),{randomUUID}=require('node:crypto'),assert=require('node:assert/strict'),fs=require('node:fs/promises');
(async()=>{
 if(process.platform!=='win32')throw Error('WINDOWS_REQUIRED');
 const bridge=new Bridge(randomUUID()),frames=[];await bridge.listen();
 bridge.on('message',m=>frames.push(m));
 try{
  const child=spawn(process.argv[2],[],{env:{...process.env,...bridge.environment()},stdio:'ignore'});
  await new Promise((resolve,reject)=>{const timeout=setTimeout(()=>{child.kill();reject(Error('NATIVE_EMITTER_TIMEOUT'));},10000);child.once('error',e=>{clearTimeout(timeout);reject(e);});child.once('exit',code=>{clearTimeout(timeout);code===0?resolve():reject(Error('NATIVE_EMITTER_EXIT'));});});
  assert.deepEqual(frames.map(f=>f.event),['engineReady','connecting','exiting']);
  assert.ok(frames.every(f=>f.pid===child.pid&&f.v===1&&!('token' in f)));
  assert.ok(frames[1].seq>frames[0].seq&&frames[2].seq>frames[1].seq);
  assert.equal(frames[1].address,'fixture.invalid:22003');
  const result={status:'PASS',scope:'Compiled XmpBridge.h emitter and real Windows named pipe; NOT full engine/game',frames:frames.length};
  await fs.writeFile('dist/windows-bridge-smoke.json',JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result));
 }finally{await bridge.close();}
})().catch(async e=>{await fs.mkdir('dist',{recursive:true});await fs.writeFile('dist/windows-bridge-smoke.json',JSON.stringify({status:'FAIL',scope:'Native emitter only, not game',error:e.message},null,2)+'\n');console.error(e.message);process.exitCode=1;});
