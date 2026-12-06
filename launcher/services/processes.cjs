'use strict';
const {execFile}=require('node:child_process');
const path=require('node:path');
const {promisify}=require('node:util');
async function gameProcesses(){
  if(process.platform!=='win32')throw Error('PROCESS_RECOVERY_REQUIRES_WINDOWS');
  const {stdout}=await promisify(execFile)(path.join(process.env.SystemRoot||'C:\\Windows','System32','tasklist.exe'),['/FO','CSV','/NH'],{windowsHide:true,timeout:10000,maxBuffer:4*1024*1024});
  return stdout.split(/\r?\n/).filter(line=>/^"(?:gta_sa|multi theft auto)\.exe",/i.test(line));
}
module.exports={gameProcesses};
