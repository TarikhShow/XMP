'use strict';
// Launch the actual installed Electron shell; never launches GTA or fabricates IPC.
const fs=require('node:fs/promises'),path=require('node:path'),{spawn,execFile}=require('node:child_process'),{promisify}=require('node:util'),assert=require('node:assert/strict');
const delay=ms=>new Promise(r=>setTimeout(r,ms));
async function machine(file){const handle=await fs.open(file,'r');try{const head=Buffer.alloc(64);assert.equal((await handle.read(head,0,64,0)).bytesRead,64);assert.equal(head.toString('ascii',0,2),'MZ');const at=head.readUInt32LE(60);assert.ok(at<16*1024*1024);const pe=Buffer.alloc(6);assert.equal((await handle.read(pe,0,6,at)).bytesRead,6);assert.equal(pe.readUInt32LE(),0x4550);return pe.readUInt16LE(4);}finally{await handle.close();}}
async function main(){
 if(process.platform!=='win32'||process.env.RUNNER_ENVIRONMENT!=='github-hosted')throw Error('HOSTED_WINDOWS_REQUIRED');
 const root=process.argv[2];assert.equal(await machine(path.join(root,'XMP.exe')),0x8664);for(const rel of ['Multi Theft Auto.exe','mta/core.dll'])assert.equal(await machine(path.join(root,'resources/engine',rel)),0x14c);assert.equal(await machine('dist/bridge-emitter.exe'),0x14c);
 const child=spawn(path.join(root,'XMP.exe'),['--remote-debugging-port=19222'],{stdio:'ignore'});let ws;
 await new Promise((resolve,reject)=>{child.once('spawn',resolve);child.once('error',reject);});
 try{
  let target;const deadline=Date.now()+60000;
  while(Date.now()<deadline){if(child.exitCode!==null)throw Error('INSTALLED_SHELL_EXITED');try{const list=await (await fetch('http://127.0.0.1:19222/json/list',{signal:AbortSignal.timeout(2000)})).json();target=list.find(t=>t.type==='page'&&t.url.endsWith('/ui/index.html'));if(target)break;}catch{}await delay(500);}
  if(!target)throw Error('INSTALLED_UI_TIMEOUT');
  ws=new WebSocket(target.webSocketDebuggerUrl);await new Promise((resolve,reject)=>{ws.addEventListener('open',resolve,{once:true});ws.addEventListener('error',reject,{once:true});});
  let seq=0;const pending=new Map();ws.addEventListener('message',e=>{const m=JSON.parse(e.data),request=pending.get(m.id);if(request){clearTimeout(request.timer);pending.delete(m.id);m.error?request.reject(Error(m.error.message)):request.resolve(m.result);}});
  const call=(method,params={})=>new Promise((resolve,reject)=>{const id=++seq,timer=setTimeout(()=>{pending.delete(id);reject(Error('CDP_TIMEOUT'));},10000);pending.set(id,{resolve,reject,timer});ws.send(JSON.stringify({id,method,params}));});
  await delay(1000);
  const result=await call('Runtime.evaluate',{expression:'(async()=>{const r=await window.xmp.state();return {ok:r.ok,version:r.data.version,phase:r.data.client.phase,nav:document.querySelectorAll("[data-route]").length,lang:document.documentElement.lang,dir:document.documentElement.dir,title:document.querySelector("#page-title").textContent};})()',awaitPromise:true,returnByValue:true});
  if(result.exceptionDetails)throw Error('REAL_PRELOAD_IPC_FAILED');const state=result.result.value;assert.equal(state.ok,true);assert.equal(state.version,'2.1.0-beta.1');assert.equal(state.phase,'Idle');assert.equal(state.nav,7);assert.equal(state.lang,'fa');assert.equal(state.dir,'rtl');assert.ok(state.title.length);
  const image=await call('Page.captureScreenshot',{format:'png'});await fs.writeFile('dist/windows-installed-shell.png',Buffer.from(image.data,'base64'));
  await fs.writeFile('dist/windows-shell-smoke.json',JSON.stringify({status:'PASS',scope:'Actual installed Electron, real preload IPC, default UI and PE architecture; NOT game acceptance',state,architecture:{shell:'x64',engine:'x86',nativeEmitter:'x86'}},null,2)+'\n');
  console.log('::notice::Installed Electron launch/real IPC and PE architecture PASS (Shell x64, Engine/Bridge x86); not gameplay');
 }finally{ws?.close();if(child.exitCode===null)await promisify(execFile)(path.join(process.env.SystemRoot,'System32/taskkill.exe'),['/PID',String(child.pid),'/T','/F']);}
}
module.exports={machine};
if(require.main===module)main().catch(async e=>{await fs.writeFile('dist/windows-shell-smoke.json',JSON.stringify({status:'FAIL',error:e.message})+'\n');console.error(e.message);process.exitCode=1;});
