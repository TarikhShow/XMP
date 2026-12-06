const {test}=require('node:test');const assert=require('node:assert/strict');const fs=require('node:fs/promises');const path=require('node:path');const os=require('node:os');const {EventEmitter}=require('node:events');const Module=require('node:module');
test('composition: strict IPC sender, persistence, double-launch guard and fail-closed missing engine',async t=>{
 const dir=await fs.mkdtemp(path.join(os.tmpdir(),'xmp-composition-'));t.after(()=>fs.rm(dir,{recursive:true,force:true}));
 const handlers=new Map(),app=new EventEmitter(),updater=new EventEmitter();let window,loaded=false,startupError=false;
 Object.assign(app,{getPath:()=>dir,getVersion:()=> '2.1.0-beta.1',requestSingleInstanceLock:()=>true,whenReady:()=>Promise.resolve(),quit:()=>{},commandLine:{appendSwitch:()=>{}},disableHardwareAcceleration:()=>{},getAppMetrics:()=>[]});
 class Window extends EventEmitter{constructor(){super();window=this;this.webContents=new EventEmitter();this.webContents.mainFrame={};Object.assign(this.webContents,{isDestroyed:()=>false,send:()=>{},setWindowOpenHandler:()=>{}});}isDestroyed(){return false;}async loadFile(){loaded=true;}}
 const old=Module._load;Module._load=function(name,...args){if(name==='electron')return {app,BrowserWindow:Window,ipcMain:{handle:(name,fn)=>handlers.set(name,fn)},dialog:{showErrorBox:()=>{startupError=true;},showSaveDialog:async()=>({filePath:path.join(dir,'diagnostics.json'),canceled:false})}};if(name==='electron-updater')return {autoUpdater:updater};return old.call(this,name,...args);};
 try{require('../main.cjs');}finally{Module._load=old;}
 for(let i=0;i<100&&!loaded&&!startupError;i++)await new Promise(r=>setTimeout(r,5));assert.equal(startupError,false);assert.equal(loaded,true);
 const sender={sender:window.webContents,senderFrame:window.webContents.mainFrame};const invoke=(name,value)=>handlers.get(name)(sender,value);
 await assert.rejects(handlers.get('settings')({sender:{},senderFrame:{}},{language:'en'}),/FORBIDDEN/);
 assert.equal((await invoke('settings',{language:'en'})).data.settings.language,'en');
 await Promise.all(['one.invalid:22003','two.invalid:22003'].map(a=>invoke('favorite',a)));assert.equal((await invoke('state')).data.favorites.length,2);
 const first=invoke('connect','one.invalid:22003'),second=invoke('connect','two.invalid:22003');const results=await Promise.all([first,second]);assert.ok(results.every(r=>r.ok===false));assert.ok(results.some(r=>r.error==='ENGINE_MANIFEST_MISSING'));assert.ok(results.some(r=>r.error==='GAME_OR_MAINTENANCE_ACTIVE'));
 const state=(await invoke('state')).data;assert.equal(state.client.phase,'LaunchFailed');assert.equal(state.guard,null);assert.equal(state.history.length,0);
 const disk=JSON.parse(await fs.readFile(path.join(dir,'preferences.json'),'utf8'));assert.equal(disk.settings.language,'en');assert.equal(disk.history.length,0);
 const exported=await invoke('exportDiagnostics');assert.equal(exported.ok,true);const report=await fs.readFile(path.join(dir,'diagnostics.json'),'utf8');for(const forbidden of ['one.invalid','two.invalid','XMP_BRIDGE_TOKEN',dir])assert.equal(report.includes(forbidden),false,forbidden);assert.ok(JSON.parse(report).issues.length>0);
});
