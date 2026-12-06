'use strict';
// Test-only process. Not a game, not shipped by build.files.
const net=require('node:net');
const delay=ms=>new Promise(r=>setTimeout(r,ms));
(async()=>{
 let seq=0;
 for(const event of ['engineReady','connecting','loading','connected','disconnected','exiting']){
  const message={v:1,epoch:1,session:process.env.XMP_BRIDGE_SESSION,token:process.env.XMP_BRIDGE_TOKEN,source:event==='connected'?'game':'core',seq:++seq,pid:process.pid,event,address:'fixture.invalid:22003'};
  await new Promise((resolve,reject)=>{const socket=net.connect(process.env.XMP_BRIDGE_PIPE,()=>socket.end(JSON.stringify(message)+'\n'));socket.on('error',reject);socket.on('close',resolve);});
  await delay(30);
 }
})().catch(()=>{process.exitCode=1;});
