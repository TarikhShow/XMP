'use strict';
const {test}=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs/promises'),path=require('node:path'),os=require('node:os');
const afterPack=require('../../scripts/managed-uninstall.cjs');const {inventory,render,nsisPath}=afterPack;
test('uninstall ownership macro enumerates only packaged files and never recursively deletes installation',async t=>{
 const root=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-owner-'));t.after(()=>fs.rm(root,{recursive:true,force:true}));
 await fs.mkdir(path.join(root,'resources/engine/config'),{recursive:true});await fs.writeFile(path.join(root,'resources/engine/config/settings.xml'),'mutable fixture');await fs.writeFile(path.join(root,'XMP.exe'),'fixture');await fs.writeFile(path.join(root,'resources/engine/core.dll'),'fixture');
 const owned=await inventory(root);await fs.writeFile(path.join(root,'personal.txt'),'not packaged');const macro=render(owned);
 assert.ok(macro.includes('Delete "$INSTDIR\\resources\\engine\\core.dll"'));assert.ok(!macro.includes('personal.txt'));assert.ok(!macro.includes('Delete "$INSTDIR\\resources\\engine\\config\\settings.xml"'));assert.ok(!/RMDir\s+\/r/i.test(macro));assert.ok(!macro.includes('*'));assert.ok(macro.indexOf('RMDir "$INSTDIR\\resources\\engine"')<macro.indexOf('RMDir "$INSTDIR\\resources"'));
 assert.equal(nsisPath('price$/file.txt'),'price$$\\file.txt');for(const p of ['../file','C:/GTA','a\\b','a"b','/absolute'])assert.throws(()=>nsisPath(p));
 const projectRoot=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-hook-'));t.after(()=>fs.rm(projectRoot,{recursive:true,force:true}));await afterPack({electronPlatformName:'win32',appOutDir:root,packager:{projectDir:path.join(projectRoot,'launcher')}});assert.ok((await fs.readFile(path.join(projectRoot,'dist/managed-uninstall.nsh'),'utf8')).includes('!macro customRemoveFiles'));await assert.rejects(afterPack({electronPlatformName:'linux'}),/WINDOWS_PACKAGE_REQUIRED/);
 if(process.platform!=='win32'){await fs.symlink(os.tmpdir(),path.join(root,'outside'));await assert.rejects(inventory(root),/SYMLINK/);}
});
