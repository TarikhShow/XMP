'use strict';
const fs = require('node:fs/promises');
const path = require('node:path');
const {randomUUID} = require('node:crypto');
const {address} = require('../core.cjs');
const PROFILES = {
  lite:{animations:false,effects:false,blur:false,shadows:false,imageQuality:'low',background:false,cacheMB:64,reducedMotion:true},
  balanced:{animations:true,effects:true,blur:false,shadows:true,imageQuality:'balanced',background:false,cacheMB:128,reducedMotion:false},
  premium:{animations:true,effects:true,blur:true,shadows:true,imageQuality:'high',background:true,cacheMB:256,reducedMotion:false}
};
function defaults() {return {schema:1,favorites:[],history:[],settings:{language:'fa',theme:'dark',accent:'gold',profile:'balanced',hardwareAcceleration:true,channel:'beta',...PROFILES.balanced},gtaPath:null,guard:null};}
function normalize(input) {
  const d=defaults(),v=input&&typeof input==='object'?input:{};
  d.favorites=Array.isArray(v.favorites)?[...new Set(v.favorites.slice(-500).flatMap(a=>{try{return[address(a)];}catch{return[];}}))]:[];
  d.history=Array.isArray(v.history)?v.history.slice(-100).filter(h=>h && typeof h.session==='string' && h.session.length<=80 && Number.isFinite(h.connectedAt) && typeof h.address==='string').flatMap(h=>{try{return[{session:h.session,address:address(h.address),connectedAt:h.connectedAt,endedAt:Number.isFinite(h.endedAt)?h.endedAt:null}];}catch{return[];}}):[];
  const s=v.settings||{};
  for(const [key,values] of Object.entries({language:['fa','en'],theme:['dark','light'],accent:['gold','silver'],profile:['lite','balanced','premium'],imageQuality:['low','balanced','high'],channel:['beta','stable']})) if(values.includes(s[key])) d.settings[key]=s[key];
  for(const k of ['animations','effects','blur','shadows','background','reducedMotion','hardwareAcceleration']) if(typeof s[k]==='boolean')d.settings[k]=s[k];
  if(Number.isInteger(s.cacheMB)&&s.cacheMB>=16&&s.cacheMB<=512)d.settings.cacheMB=s.cacheMB;
  if(typeof v.gtaPath==='string'&&path.isAbsolute(v.gtaPath)&&v.gtaPath.length<1024)d.gtaPath=v.gtaPath;
  if(v.guard&&typeof v.guard.session==='string')d.guard={session:v.guard.session.slice(0,80),pid:Number.isSafeInteger(v.guard.pid)&&v.guard.pid>0?v.guard.pid:null};
  return d;
}
class Settings {
  constructor(filename){this.filename=filename;this.data=defaults();this.queue=Promise.resolve();this.recovery=null;}
  async load(){
    await fs.mkdir(path.dirname(this.filename),{recursive:true});
    try {
      if((await fs.stat(this.filename)).size>1024*1024)throw Error('CONFIG_TOO_LARGE');
      const parsed=JSON.parse(await fs.readFile(this.filename,'utf8'));
      if(parsed.schema!==undefined&&parsed.schema!==1)throw Error('CONFIG_SCHEMA_UNSUPPORTED');
      this.data=normalize(parsed);
    } catch(e) {
      if(e.code!=='ENOENT'){
        await fs.rename(this.filename,`${this.filename}.corrupt-${randomUUID()}`);
        this.recovery='CONFIG_PRESERVED_AND_DEFAULTS_LOADED';
        try{this.data=normalize(JSON.parse(await fs.readFile(this.filename+'.bak','utf8')));this.recovery='CONFIG_PRESERVED_AND_BACKUP_LOADED';}catch{}
      }
    }
    return this.snapshot();
  }
  snapshot(){return structuredClone(this.data);}
  transact(fn){
    const job=this.queue.then(async()=>{
      const draft=this.snapshot();await fn(draft);const next=normalize(draft);
      const temp=this.filename+'.tmp-'+randomUUID();
      try{
        const handle=await fs.open(temp,'wx',0o600);try{await handle.writeFile(JSON.stringify(next,null,2));await handle.sync();}finally{await handle.close();}
        try{await fs.copyFile(this.filename,this.filename+'.bak');}catch(e){if(e.code!=='ENOENT')throw e;}
        await fs.rename(temp,this.filename);this.data=next;return this.snapshot();
      }finally{await fs.unlink(temp).catch(()=>{});}
    });this.queue=job.catch(()=>{});return job;
  }
}
module.exports={Settings,defaults,normalize,PROFILES};
