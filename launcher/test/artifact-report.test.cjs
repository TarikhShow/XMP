'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const {report}=require('../../scripts/artifact-report.cjs');
test('artifact report preserves failed/skipped outcomes and fails closed on missing output',async t=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-report-'));t.after(()=>fs.rm(root,{recursive:true,force:true}));await fs.mkdir(path.join(root,'launcher'));await fs.writeFile(path.join(root,'launcher/package.json'),JSON.stringify({version:'2.1.0-beta.1'}));
 const failed=await report(root,{XMP_JOB_STATUS:'failure',XMP_ENGINE_OUTCOME:'failure',XMP_SHELL_OUTCOME:'skipped'});assert.equal(failed.completeness,'FAILED_OR_INCOMPLETE');assert.equal(failed.stages.engine,'failure');assert.equal(failed.stages.shell,'skipped');assert.equal(failed.releaseStatus,'UNVALIDATED_NOT_A_RELEASE');assert.equal(failed.missing.length,8);
 await assert.rejects(report(root,{XMP_JOB_STATUS:'success'}),/ARTIFACT_COMPLETENESS_FAILED/);assert.equal(JSON.parse(await fs.readFile(path.join(root,'dist/artifact-report.json'),'utf8')).completeness,'FAILED_OR_INCOMPLETE');
});
test('artifact completeness never certifies game validation or public release',async t=>{
 // These are bookkeeping fixtures, NOT executable or native acceptance fixtures.
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-report-'));t.after(()=>fs.rm(root,{recursive:true,force:true}));await fs.mkdir(path.join(root,'launcher'));await fs.mkdir(path.join(root,'dist/launcher'),{recursive:true});await fs.writeFile(path.join(root,'launcher/package.json'),JSON.stringify({version:'2.1.0-beta.1'}));
 for(const name of ['launcher/XMP-Launcher-2.1.0-beta.1-Setup.exe','launcher/XMP-Launcher-2.1.0-beta.1-Setup.exe.blockmap','launcher/beta.yml','engine-manifest.json','windows-installed-shell.png'])await fs.writeFile(path.join(root,'dist',name),'NON EXECUTABLE TEST FIXTURE');for(const name of ['bridge','installer','shell'])await fs.writeFile(path.join(root,`dist/windows-${name}-smoke.json`),'{"status":"PASS"}');
 const env={XMP_JOB_STATUS:'success',...Object.fromEntries(['ENGINE','SHELL','BRIDGE','INSTALLER'].map(n=>[`XMP_${n}_OUTCOME`,'success']))};const r=await report(root,env);assert.equal(r.completeness,'CI_CHECKS_PASSED');assert.equal(r.releaseStatus,'UNVALIDATED_NOT_A_RELEASE');assert.match(r.gameValidation,/BLOCKED/);assert.ok(r.files.every(f=>/^[0-9a-f]{64}$/.test(f.sha256)));env.XMP_JOB_STATUS='failure';assert.equal((await report(root,env)).completeness,'FAILED_OR_INCOMPLETE');
});
