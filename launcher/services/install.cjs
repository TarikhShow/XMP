'use strict';
const fs=require('node:fs/promises');const syncfs=require('node:fs');const path=require('node:path');const {createHash,randomUUID}=require('node:crypto');
const hash=filename=>new Promise((resolve,reject)=>{const h=createHash('sha256'),s=syncfs.createReadStream(filename);s.on('error',reject);s.on('data',b=>h.update(b));s.on('end',()=>resolve(h.digest('hex')));});
function manifest(input){
  if(!input||input.schema!==1||!Array.isArray(input.files)||input.files.length===0||input.files.length>50000||typeof input.engineSha!=='string'||!/^[a-f0-9]{40}$/.test(input.engineSha))throw Error('MANIFEST_INVALID');
  const seen=new Set();
  for(const f of input.files){
    if(!f||typeof f.path!=='string'||!f.path||f.path.length>240||f.path.includes('\\')||f.path.split('/').some(p=>!p||p==='.'||p==='..'||/[\x00-\x1f:<>"|?*]/.test(p)||/[. ]$/.test(p)||/^(con|prn|aux|nul|com[0-9]|lpt[0-9])(?:\.|$)/i.test(p))||path.posix.isAbsolute(f.path)||!Number.isSafeInteger(f.bytes)||f.bytes<0||!/^[a-f0-9]{64}$/.test(f.sha256||''))throw Error('MANIFEST_PATH_OR_HASH_INVALID');
    const key=f.path.toLowerCase();if(seen.has(key))throw Error('MANIFEST_DUPLICATE');seen.add(key);
  }return input;
}
async function inside(root,relative,allowMissing=false){
  const base=await fs.realpath(root);let at=base;
  for(const part of relative.split('/')){
    at=path.join(at,part);
    try{const st=await fs.lstat(at);if(st.isSymbolicLink())throw Error('MANAGED_SYMLINK_REJECTED');}
    catch(e){if(e.code==='ENOENT'&&allowMissing)continue;throw e;}
  }
  if(!at.startsWith(base+path.sep))throw Error('PATH_ESCAPE');return at;
}
class Installation {
  constructor(root,manifestPath){this.root=root;this.manifestPath=manifestPath;this.busy=false;this.last=null;}
  async read(){return manifest(JSON.parse(await fs.readFile(this.manifestPath,'utf8')));}
  async validate(){
    if(this.busy)throw Error('INSTALLATION_BUSY');this.busy=true;
    try{const m=await this.read(),issues=[];let checked=0;
      for(const f of m.files){try{const file=await inside(this.root,f.path);const st=await fs.stat(file);if(!st.isFile()||st.size!==f.bytes||await hash(file)!==f.sha256)issues.push({path:f.path,code:'FILE_CORRUPT'});}catch(e){issues.push({path:f.path,code:e.code==='ENOENT'?'FILE_MISSING':'FILE_UNSAFE_OR_UNREADABLE'});}checked++;}
      return this.last={ok:issues.length===0,checked,issues,engineSha:m.engineSha,checkedAt:Date.now()};
    }finally{this.busy=false;}
  }
  async repair(source,backupRoot){
    if(this.busy)throw Error('INSTALLATION_BUSY');this.busy=true;let repaired=0;
    try{const m=await this.read();const plan=[];
      // Validate every candidate before modifying any managed file.
      for(const f of m.files){let good=false;try{const target=await inside(this.root,f.path);good=(await fs.stat(target)).size===f.bytes&&await hash(target)===f.sha256;}catch{}
        if(!good){const src=await inside(source,f.path);if((await fs.stat(src)).size!==f.bytes||await hash(src)!==f.sha256)throw Error('REPAIR_SOURCE_INVALID');const dest=await inside(this.root,f.path,true);plan.push({src,dest,f});}}
      const backup=path.join(backupRoot,randomUUID());await fs.mkdir(backup,{recursive:true});
      for(const {src,dest,f} of plan){await fs.mkdir(path.dirname(dest),{recursive:true});await inside(this.root,f.path,true);const tmp=dest+'.xmp-'+randomUUID();
        try{await fs.copyFile(src,tmp,syncfs.constants.COPYFILE_EXCL);if(await hash(tmp)!==f.sha256)throw Error('REPAIR_COPY_INVALID');
          try{const old=path.join(backup,f.path);await fs.mkdir(path.dirname(old),{recursive:true});await fs.copyFile(dest,old);}catch(e){if(e.code!=='ENOENT')throw e;}
          await fs.rename(tmp,dest);repaired++;
        }finally{await fs.unlink(tmp).catch(()=>{});}}
      return {repaired,backupSaved:plan.length>0};
    }finally{this.busy=false;}
  }
}
module.exports={Installation,manifest,inside,hash};
