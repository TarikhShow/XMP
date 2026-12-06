'use strict';
// Build-time ownership inventory, never supplied by the installed/untrusted app directory.
const fs=require('node:fs/promises'),path=require('node:path');
function nsisPath(relative){
 if(!relative||relative.split('/').some(p=>!p||p==='.'||p==='..')||/[\x00-\x1f"<>:|?*\\]/.test(relative))throw Error('UNSAFE_UNINSTALL_PATH');
 return relative.replace(/\$/g,()=> '$$').replaceAll('/','\\');
}
async function inventory(root,relative=''){
 const files=[],dirs=[];
 for(const item of await fs.readdir(path.join(root,relative),{withFileTypes:true})){
  const rel=relative?relative+'/'+item.name:item.name;nsisPath(rel);
  if(item.isSymbolicLink())throw Error('UNINSTALL_INVENTORY_SYMLINK');
  if(item.isDirectory()){const nested=await inventory(root,rel);files.push(...nested.files);dirs.push(rel,...nested.dirs);}
  else if(item.isFile())files.push(rel);else throw Error('UNINSTALL_INVENTORY_SPECIAL_FILE');
 }
 return {files:files.sort(),dirs:dirs.sort((a,b)=>b.split('/').length-a.split('/').length||a.localeCompare(b))};
}
function removable(relative){
 const parts=relative.toLowerCase().split('/');
 // Engine-owned mutable data is intentionally retained even if shipped as defaults.
 if(parts[0]==='resources'&&parts[1]==='engine'){
  const engine=parts.slice(2);
  if(engine.some(p=>['config','logs','screenshots','resources','cache'].includes(p)))return false;
  if(engine[0]==='server'&&/\.(conf|xml|db|sqlite)$/i.test(relative))return false;
 }
 return true;
}
function render({files,dirs}){
 return ['; Generated from the exact packaged payload. Never recursively remove unknown files.','!macro customRemoveFiles','  SetOutPath "$TEMP"',...files.filter(removable).map(f=>'  Delete "$INSTDIR\\'+nsisPath(f)+'"'),'  Delete "$INSTDIR\\${UNINSTALL_FILENAME}"',...dirs.map(d=>'  RMDir "$INSTDIR\\'+nsisPath(d)+'"'),'  RMDir "$INSTDIR"','!macroend',''].join('\n');
}
async function afterPack(context){
 if(context.electronPlatformName!=='win32')throw Error('WINDOWS_PACKAGE_REQUIRED');
 const data=await inventory(context.appOutDir),out=context.packager.projectDir;
 const filename=path.resolve(out,'../dist/managed-uninstall.nsh');await fs.mkdir(path.dirname(filename),{recursive:true});await fs.writeFile(filename,render(data));
}
module.exports=afterPack;Object.assign(module.exports,{inventory,render,nsisPath,removable});
