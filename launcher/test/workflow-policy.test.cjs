'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
// Existing builder dev dependency, no new product dependency.
const yaml=require('js-yaml');
test('parsed Desktop workflow has only manual/read-only/pinned actions and no persistent checkout credentials',()=>{
 const text=fs.readFileSync(path.resolve(__dirname,'../../.github/workflows/build-desktop.yml'),'utf8'),doc=yaml.load(text);
 assert.deepEqual(Object.keys(doc.on),['workflow_dispatch']);assert.deepEqual(doc.permissions,{contents:'read'});assert.equal(Object.keys(doc.jobs).length,5);
 assert.ok(!/secrets\.|secrets\[|GITHUB_TOKEN\s*:|id-token\s*:/i.test(text));
 assert.equal(doc.on.workflow_dispatch.inputs.publish_existing_beta.default,false);
 const release=doc.jobs['publish-verified-beta'];assert.equal(release.if,'${{ inputs.publish_existing_beta && !inputs.native_validation && !inputs.evidence_run && !inputs.installer_run }}');assert.deepEqual(release.permissions,{contents:'write',actions:'read'});assert.equal(release.steps[0].with['run-id'],47631010766);const publish=release.steps[1].run;for(const expected of ['3a59ce2dd80d6146b3417674205f256ff1d381f535b5033ede0be02085913066','gh release upload v2.1.0-beta.1','-not $release.isDraft',"$release.targetCommitish -ne '5e631b1664652d0b912f2817e7aa107d3e37013f'"])assert.ok(publish.includes(expected));assert.ok(!publish.includes('--clobber'));
 const installer=doc.jobs['native-installer'];assert.equal(installer.uses,'./.github/workflows/validate-native-installer.yml');assert.deepEqual(installer.permissions,{contents:'read',actions:'read'});assert.equal(installer.if,"${{ inputs.installer_run != '' && !inputs.publish_existing_beta }}");
 const native=doc.jobs['native-validation'];assert.equal(native.if,'${{ inputs.native_validation && !inputs.evidence_run && !inputs.installer_run }}');assert.equal(native.uses,'./.github/workflows/validate-native-windows.yml');assert.equal(native.secrets,undefined);
 assert.equal(doc.on.workflow_dispatch.inputs.native_validation.default,false);assert.equal(doc.on.workflow_dispatch.inputs.evidence_run.default,'');
 const collect=doc.jobs['collect-native-evidence'];assert.equal(collect.if,"${{ inputs.evidence_run != '' && !inputs.installer_run }}");assert.deepEqual(collect.permissions,{contents:'read',actions:'read'});assert.equal(collect['runs-on'],'windows-2025-vs2026');assert.ok(collect.steps.every(s=>!s['continue-on-error']));assert.equal(collect.steps[0].with['persist-credentials'],false);
 const job=doc.jobs['build-windows'];assert.equal(job.if,'${{ !inputs.publish_existing_beta && !inputs.native_validation && !inputs.evidence_run && !inputs.installer_run }}');assert.equal(job.permissions,undefined);assert.equal(job['runs-on'],'windows-2025-vs2026');assert.equal(job['continue-on-error'],undefined);assert.equal(job.environment,undefined);
 for(const step of job.steps){assert.equal(step['continue-on-error'],undefined);if(step.uses){assert.match(step.uses,/^actions\/(checkout|setup-python|setup-node|cache|upload-artifact)@[a-f0-9]{40}$/);if(step.uses.startsWith('actions/checkout@'))assert.equal(step.with['persist-credentials'],false);if(step.uses.startsWith('actions/upload-artifact@')){assert.ok(step.with.name.includes('2.1.0-beta.1'));assert.ok(step.with.name.includes('github.run_id'));assert.equal(step.with['retention-days'],7);}}
  if(step.run)assert.ok(!/git\s+(push|tag)|gh\s+(release|api)|npm\s+publish|--publish\s+(always|onTag)|printenv|Get-ChildItem\s+Env:|set\s+-x/i.test(step.run));
 }
 const report=job.steps.find(s=>s.run==='node scripts/artifact-report.cjs');assert.equal(report.if,'always()');for(const name of ['ENGINE','SHELL','BRIDGE','INSTALLER'])assert.ok(report.env[`XMP_${name}_OUTCOME`].includes('.outcome'));
 const artifact=job.steps.find(s=>s.with?.name?.endsWith('-unvalidated'));assert.ok(artifact.with.path.includes('dist/artifact-report.json'));assert.ok(artifact.with.path.includes('dist/SHA256SUMS.txt'));
 assert.match(require('../package.json').scripts.dist,/--publish never$/);
});

test('pushing this tree cannot auto-trigger any other checked-in workflow',()=>{for(const name of fs.readdirSync(path.resolve(__dirname,'../../.github/workflows'))){const doc=yaml.load(fs.readFileSync(path.resolve(__dirname,'../../.github/workflows',name),'utf8'));assert.deepEqual(Object.keys(doc.on),name==='validate-native-windows.yml'?['workflow_dispatch','workflow_call']:name==='validate-native-installer.yml'?['workflow_call']:['workflow_dispatch'],name);assert.deepEqual(doc.permissions,{contents:'read'},name);}});

test('dedicated native validation stays read-only with independent non-skippable real Windows IPC',()=>{
 const doc=yaml.load(fs.readFileSync(path.resolve(__dirname,'../../.github/workflows/validate-native-windows.yml'),'utf8'));
 assert.deepEqual(doc.jobs.native.strategy.matrix.mode,['baseline','patched']);assert.equal(doc.jobs.native.strategy['fail-fast'],false);
 for(const [name,job] of Object.entries(doc.jobs)){
  assert.equal(job['runs-on'],'windows-2025-vs2026');assert.equal(job.needs,undefined);assert.equal(job['continue-on-error'],undefined);assert.equal(job.permissions,undefined);
  for(const step of job.steps){assert.equal(step['continue-on-error'],undefined);if(step.uses){assert.match(step.uses,/^actions\/(checkout|setup-python|cache|upload-artifact)@[a-f0-9]{40}$/);if(step.uses.startsWith('actions/checkout@'))assert.equal(step.with['persist-credentials'],false);if(step.uses.startsWith('actions/upload-artifact@'))assert.equal(step.if,step.with.name.startsWith('XMP-COMPLETE-Native-Runtime-')?"always() && matrix.mode == 'patched'":'always()');}}
 }
 assert.ok(doc.jobs.ipc.steps.some(s=>s.run==='./scripts/windows-ipc-validation.ps1'));
 const script=fs.readFileSync(path.resolve(__dirname,'../../scripts/collect-windows-evidence.ps1'),'utf8');assert.ok(script.includes("$run.headBranch -ne 'arena/9b9dce2f-xmp'"));assert.ok(!/git\s+(push|tag)|gh\s+release|Invoke-Expression/.test(script));
});
