'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs/promises'),os=require('node:os'),path=require('node:path');
test('security overrides retain builder archive extraction, file matching and asar roundtrip APIs',async t=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-build-deps-'));t.after(()=>fs.rm(dir,{recursive:true,force:true}));
 const tar=require('tar');assert.equal(require('tar/package.json').version,'8.1.3');
 const src=path.join(dir,'src'),dest=path.join(dir,'dest');await fs.mkdir(src);await fs.mkdir(dest);await fs.writeFile(path.join(src,'payload.txt'),'XMP build dependency regression');
 const archive=path.join(dir,'payload.tgz');await tar.create({cwd:src,file:archive,gzip:true},['payload.txt']);await tar.extract({cwd:dest,file:archive});assert.equal(await fs.readFile(path.join(dest,'payload.txt'),'utf8'),'XMP build dependency regression');
 const {FileMatcher}=require('app-builder-lib/out/fileMatcher');const matcher=new FileMatcher(src,dest,x=>x,['**/*.txt','!**/*.secret']);const patterns=[];matcher.computeParsedPatterns(patterns);assert.ok(patterns.some(p=>p.match('payload.txt')));
 const {createRequire}=require('node:module'),builderRequire=createRequire(require.resolve('app-builder-lib/package.json'));assert.equal(builderRequire('minimatch/package.json').version,'11.0.10');assert.equal(builderRequire('minimatch').minimatch('services/client.cjs','services/**/*.cjs'),true);
 const asar=require('@electron/asar'),asarPath=path.join(dir,'app.asar');await asar.createPackage(src,asarPath);assert.equal(asar.extractFile(asarPath,'payload.txt').toString(),'XMP build dependency regression');
 require('app-builder-lib/out/util/electronGet');require('app-builder-lib/out/targets/archive');
});
test('real builder hook resolver accepts afterPack inside the launcher workspace',()=>{const {execFileSync}=require('node:child_process');execFileSync(process.execPath,['-e',`const {resolveFunction}=require('app-builder-lib/out/util/resolve');const config=require('./package.json').build;resolveFunction('commonjs',config.afterPack,'afterPack',process.cwd()).then(fn=>{if(typeof fn!=='function')process.exitCode=1;}).catch(e=>{console.error(e.message);process.exitCode=1;});`],{cwd:path.resolve(__dirname,'..'),stdio:'pipe'});});
