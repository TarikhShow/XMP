'use strict';
// Artifact bookkeeping only. Never turns a failed job into a successful build.
const fs=require('node:fs/promises'),path=require('node:path');
const {hash}=require('../launcher/services/install.cjs');
async function report(root,env=process.env){
 const pkg=JSON.parse(await fs.readFile(path.join(root,'launcher/package.json'),'utf8'));
 if(!/^\d+\.\d+\.\d+-beta\.\d+$/.test(pkg.version))throw Error('BETA_VERSION_REQUIRED');
 const out=path.join(root,'dist');await fs.mkdir(out,{recursive:true});
 const installer=`XMP-Launcher-${pkg.version}-Setup.exe`;
 const expected=[`launcher/${installer}`,`launcher/${installer}.blockmap`,'launcher/beta.yml','engine-manifest.json','windows-bridge-smoke.json','windows-installer-smoke.json','windows-shell-smoke.json','windows-installed-shell.png'];
 const files=[],missing=[];for(const name of expected){try{const file=path.join(out,name),st=await fs.stat(file);if(!st.isFile()||!st.size)throw Error('EMPTY_OR_NOT_FILE');files.push({path:name,bytes:st.size,sha256:await hash(file)});}catch{missing.push(name);}}
 const stages=Object.fromEntries(['ENGINE','SHELL','BRIDGE','INSTALLER'].map(name=>[name.toLowerCase(),env[`XMP_${name}_OUTCOME`]||'not_run']));
 const smoke={};for(const name of ['bridge','installer','shell']){try{smoke[name]=JSON.parse(await fs.readFile(path.join(out,`windows-${name}-smoke.json`),'utf8')).status==='PASS';}catch{smoke[name]=false;}}
 const passed=env.XMP_JOB_STATUS==='success'&&Object.values(stages).every(v=>v==='success')&&Object.values(smoke).every(Boolean)&&!missing.length;
 const result={schema:1,version:pkg.version,sourceCommit:env.GITHUB_SHA||null,runId:env.GITHUB_RUN_ID||null,runAttempt:env.GITHUB_RUN_ATTEMPT||null,upstreamSha:'1872235d9331ad74ba7f57de49e8346a55580be6',shellArchitecture:'x64',engineArchitecture:'x86',priorJobStatus:env.XMP_JOB_STATUS||'unknown',stages,smoke,completeness:passed?'CI_CHECKS_PASSED':'FAILED_OR_INCOMPLETE',releaseStatus:'UNVALIDATED_NOT_A_RELEASE',gameValidation:'BLOCKED_NO_GTA_ACCEPTANCE',files,missing};
 await fs.writeFile(path.join(out,'artifact-report.json'),JSON.stringify(result,null,2)+'\n');
 await fs.writeFile(path.join(out,'SHA256SUMS.txt'),files.map(f=>`${f.sha256}  ${f.path}`).join('\n')+'\n');
 if(env.XMP_JOB_STATUS==='success'&&!passed)throw Error('ARTIFACT_COMPLETENESS_FAILED: '+JSON.stringify({missing,stages,smoke,priorJobStatus:env.XMP_JOB_STATUS}));
 return result;
}
module.exports={report};
function summarize(r){
 console.log(r.completeness);
 const installer=r.files.find(f=>f.path.endsWith('-Setup.exe'));
 if(installer)console.log(`::notice::Installer ${installer.path} bytes=${installer.bytes} SHA256=${installer.sha256} source=${r.sourceCommit} validation=${r.completeness}`);
}
if(require.main===module){const root=path.resolve(__dirname,'..');report(root).then(summarize).catch(async e=>{try{summarize(JSON.parse(await fs.readFile(path.join(root,'dist/artifact-report.json'),'utf8')));}catch{}console.error(e.message);process.exitCode=1;});}
