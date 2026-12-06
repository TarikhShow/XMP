'use strict';
const fs=require('node:fs/promises'),path=require('node:path');
const {Installation}=require('../launcher/services/install.cjs');
(async()=>{
 const root=path.resolve(__dirname,'..'),blockers=[];
 if(process.platform!=='win32')blockers.push('WINDOWS_MSVC_RUNNER_REQUIRED_FOR_ENGINE_AND_INSTALLER');
 for(const rel of ['upstream/InstallFiles/Multi Theft Auto.exe','upstream/InstallFiles/mta/core.dll','dist/engine-manifest.json'])try{await fs.access(path.join(root,rel));}catch{blockers.push('MISSING:'+rel);}
 if(!blockers.length){try{const install=new Installation(path.join(root,'upstream/InstallFiles'),path.join(root,'dist/engine-manifest.json'));const m=await install.read();if(m.bridgeVersion!==1)blockers.push('BRIDGE_MANIFEST_MISMATCH');else if(!(await install.validate()).ok)blockers.push('ENGINE_INTEGRITY_FAILED');}catch{blockers.push('MANIFEST_INVALID');}}
 console.log(JSON.stringify({status:blockers.length?'BLOCKED':'PASS',blockers,publication:'disabled (--publish never)'},null,2));if(blockers.length)process.exitCode=2;
})().catch(()=>{console.error('BUILD_PREFLIGHT_FAILED');process.exitCode=1;});
