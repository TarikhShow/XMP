'use strict';
const {app,BrowserWindow,ipcMain,dialog}=require('electron');
const {autoUpdater}=require('electron-updater');
const fs=require('node:fs/promises'),syncfs=require('node:fs'),path=require('node:path');
const {Settings,normalize,defaults,PROFILES}=require('./services/settings.cjs');
const {Client}=require('./services/client.cjs');
const {Servers}=require('./services/servers.cjs');
const {Installation}=require('./services/install.cjs');
const {address}=require('./core.cjs');
const {gameProcesses}=require('./services/processes.cjs');
const userData=app.getPath('userData'),filename=path.join(userData,'preferences.json');
let boot=defaults();try{if(syncfs.statSync(filename).size<=1024*1024)boot=normalize(JSON.parse(syncfs.readFileSync(filename,'utf8')));}catch{}
if(!boot.settings.hardwareAcceleration)app.disableHardwareAcceleration();
app.commandLine.appendSwitch('disk-cache-size',String(boot.settings.cacheMB*1024*1024));
const store=new Settings(filename),servers=new Servers();
const root=app.isPackaged?path.join(process.resourcesPath,'engine'):path.resolve(__dirname,'../upstream/InstallFiles');
const manifestPath=app.isPackaged?path.join(process.resourcesPath,'engine-manifest.json'):path.resolve(__dirname,'../dist/engine-manifest.json');
const installation=new Installation(root,manifestPath);
let win,client,guardAtStartup=null,update={phase:'idle'},updateBusy=false,maintenance=false,closing=false,launchPending=false;
const notices=[];
function note(code){notices.unshift({code,at:Date.now()});notices.splice(50);publish();}
function active(){return !!(client?.locked||guardAtStartup||launchPending);}
function state(){return {version:app.getVersion(),...store.snapshot(),client:guardAtStartup?{phase:'StateUnknown',code:'PREVIOUS_SESSION_UNVERIFIED',active:true}:client?.snapshot(),update,installation:installation.last,recovery:store.recovery,notices,performance:{restartRequired:['hardwareAcceleration','cacheMB'].some(k=>boot.settings[k]!==store.data.settings[k])},maintenance};}
function publish(){if(win&&!win.isDestroyed()&&!win.webContents.isDestroyed())win.webContents.send('xmp:state',state());}
function codeFor(e){const code=e.code||e.message||'';return /^[A-Z0-9_]{2,80}$/.test(code)?code:'OPERATION_FAILED';}
function handle(name,fn){ipcMain.handle(name,async(event,value)=>{
  if(!win||event.sender!==win.webContents||event.senderFrame!==win.webContents.mainFrame)throw Error('FORBIDDEN');
  try{return {ok:true,data:await fn(value)};}catch(e){const code=codeFor(e);note(code);return {ok:false,error:code};}
});}
async function idleOnly(fn){if(active()||maintenance)throw Error('GAME_OR_MAINTENANCE_ACTIVE');maintenance=true;publish();try{return await fn();}finally{maintenance=false;publish();}}
async function preflight(){
  let result;try{const m=await installation.read();if(m.bridgeVersion!==1||!['multi theft auto.exe','mta/core.dll'].every(name=>m.files.some(f=>f.path.toLowerCase()===name)))throw Error('ENGINE_MANIFEST_INCOMPATIBLE');result=await installation.validate();}catch(e){if(e.code==='ENOENT')throw Error('ENGINE_MANIFEST_MISSING');throw e;}
  if(!result.ok)throw Error('ENGINE_VALIDATION_FAILED');
  if(store.data.gtaPath){try{await fs.access(path.join(store.data.gtaPath,'gta_sa.exe'));}catch{throw Error('GTA_NOT_FOUND');}}
}
async function connect(value){
  if(active()||launchPending||maintenance||updateBusy||['downloading','ready'].includes(update.phase))throw Error('GAME_OR_MAINTENANCE_ACTIVE');
  const target=value?address(value):null;
  launchPending=true;
  try{await store.transact(d=>{d.guard={session:'launch-pending',pid:null};});return await client.start(target);}
  catch(e){if(!client.locked)await store.transact(d=>{d.guard=null;});throw e;}
  finally{launchPending=false;}
}
async function diagnose(){
  const issues=[];
  try{const r=await idleOnly(()=>installation.validate());if(!r.ok)issues.push({code:'ENGINE_VALIDATION_FAILED',files:r.issues});}catch(e){issues.push({code:codeFor(e)});}
  if(!store.data.gtaPath)issues.push({code:'GTA_PATH_NOT_SELECTED',detail:'Engine still owns first-run GTA selection; this optional path is for diagnostics only.'});
  else try{await fs.access(path.join(store.data.gtaPath,'gta_sa.exe'));issues.push({code:'GTA_VERSION_UNKNOWN'});}catch{issues.push({code:'GTA_NOT_FOUND'});}
  if(client.state.phase==='StateUnknown'||guardAtStartup)issues.push({code:'BRIDGE_OR_SESSION_UNKNOWN'});
  if(servers.error)issues.push({code:servers.error});
  let diskAvailableBytes=null;try{const disk=await fs.statfs(userData);diskAvailableBytes=disk.bavail*disk.bsize;}catch{issues.push({code:'DISK_SPACE_UNKNOWN'});}
  return {schema:1,diskAvailableBytes,version:app.getVersion(),platform:process.platform,architecture:process.arch,at:Date.now(),client:{phase:state().client.phase,code:state().client.code||null},issues,update:{phase:update.phase},performance:store.data.settings.profile,notices:notices.map(n=>({...n}))};
}
if(!app.requestSingleInstanceLock()){app.quit();}else{
  app.on('second-instance',()=>{if(win){if(win.isMinimized())win.restore();win.focus();}});
  app.whenReady().then(async()=>{
    await store.load();if(store.recovery)notices.push({code:store.recovery,at:Date.now()});guardAtStartup=store.data.guard;
    // A persisted known PID can be cleared only if it is no longer running.
    // A marker without a PID remains unknown rather than silently allowing a second game.
    if(guardAtStartup?.pid){try{process.kill(guardAtStartup.pid,0);}catch(e){if(e.code==='ESRCH'){guardAtStartup=null;await store.transact(d=>{d.guard=null;});}}}
    client=new Client({executable:path.join(root,'Multi Theft Auto.exe'),preflight});
    let lastGuard='';
    client.on('state',s=>{
      const guard=s.active?{session:s.session,pid:s.pid}:null,key=JSON.stringify(guard);
      if(key!==lastGuard){lastGuard=key;store.transact(d=>{d.guard=guard;}).catch(()=>note('STATE_PERSIST_FAILED'));}
      publish();
    });
    client.on('connected',entry=>{store.transact(d=>{d.history.push({...entry,endedAt:null});}).then(publish,()=>note('HISTORY_PERSIST_FAILED'));});
    client.on('session-ended',entry=>{store.transact(d=>{for(const h of d.history)if(h.session===entry.session&&!h.endedAt)h.endedAt=entry.endedAt;}).then(publish,()=>note('HISTORY_PERSIST_FAILED'));});
    win=new BrowserWindow({width:1320,height:860,minWidth:800,minHeight:600,title:'XMP',backgroundColor:'#0c0e11',autoHideMenuBar:true,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,nodeIntegration:false,sandbox:true,backgroundThrottling:true}});
    win.webContents.setWindowOpenHandler(()=>({action:'deny'}));win.webContents.on('will-navigate',e=>e.preventDefault());
    handle('state',()=>state());
    handle('connect',connect);
    handle('quickLaunch',()=>{const last=store.data.history.at(-1);if(!last)throw Error('NO_SUCCESSFUL_SESSION');return connect(last.address);});
    handle('favorite',async value=>{const a=address(value);await store.transact(d=>{d.favorites=d.favorites.includes(a)?d.favorites.filter(v=>v!==a):[...d.favorites,a].slice(-500);});publish();return store.data.favorites;});
    handle('servers',async()=>{const result=await servers.refresh();publish();return result;});
    handle('cancelServers',()=>servers.cancel());
    handle('settings',async value=>{if(!value||typeof value!=='object'||Array.isArray(value))throw Error('SETTINGS_INVALID');await store.transact(d=>{if(value.reset)d.settings=defaults().settings;else{if(value.profile&&PROFILES[value.profile])d.settings={...d.settings,...PROFILES[value.profile]};for(const key of Object.keys(defaults().settings))if(Object.hasOwn(value,key))d.settings[key]=value[key];}});publish();return state();});
    handle('chooseGta',async()=>{const pick=await dialog.showOpenDialog(win,{properties:['openDirectory']});if(pick.canceled)return null;await fs.access(path.join(pick.filePaths[0],'gta_sa.exe')).catch(()=>{throw Error('GTA_NOT_FOUND');});await store.transact(d=>{d.gtaPath=pick.filePaths[0];});publish();return {found:true,compatibility:'Unknown'};});
    handle('recoverSession',async()=>{
      if(maintenance||launchPending||!['StateUnknown','UnexpectedExit'].includes(state().client.phase))throw Error('SESSION_RECOVERY_NOT_APPLICABLE');
      maintenance=true;
      try{
        if((await gameProcesses()).length)throw Error('GAME_PROCESS_STILL_RUNNING');
        const answer=await dialog.showMessageBox(win,{type:'warning',buttons:['Cancel','Confirm game is closed'],defaultId:0,cancelId:0,title:'XMP session recovery',message:'Windows reports no standard GTA/XMP engine process. Confirm that the game and engine are fully closed. This does not terminate processes or roll back installation.'});
        if(answer.response!==1)return null;
        if((await gameProcesses()).length)throw Error('GAME_PROCESS_STILL_RUNNING');
        await client.finish('Exited','NO_GAME_PROCESS_CONFIRMED');guardAtStartup=null;
        await store.transact(d=>{d.guard=null;});publish();return {recovered:true};
      }finally{maintenance=false;publish();}
    });
    handle('validate',()=>idleOnly(async()=>{const result=await installation.validate();publish();return result;}));
    handle('repair',()=>idleOnly(async()=>{const pick=await dialog.showOpenDialog(win,{title:'Select verified offline engine files',properties:['openDirectory']});if(pick.canceled)return null;const result=await installation.repair(pick.filePaths[0],path.join(userData,'repair-backups'));note('REPAIR_COMPLETED');return result;}));
    handle('diagnostics',diagnose);
    handle('exportDiagnostics',async()=>{const data=await diagnose();const pick=await dialog.showSaveDialog(win,{defaultPath:'XMP-diagnostics.json',filters:[{name:'JSON',extensions:['json']}]});if(pick.canceled)return null;await fs.writeFile(pick.filePath,JSON.stringify(data,null,2),{mode:0o600});return {saved:true};});
    handle('metrics',()=>({at:Date.now(),processes:app.getAppMetrics().map(p=>({type:p.type,cpu:p.cpu.percentCPUUsage,workingSetKB:p.memory.workingSetSize})),note:'Working sets include shared pages; do not interpret their sum as unique RAM.'}));
    handle('licenses',()=>dialog.showMessageBox(win,{title:'XMP — Licenses',message:'XMP is a GPLv3 modified build of Multi Theft Auto: San Andreas; not affiliated with MTA or Rockstar. Source: github.com/TarikhShow/XMP; upstream: github.com/multitheftauto/mtasa-blue. Engine source SHA: 1872235d9331ad74ba7f57de49e8346a55580be6. Electron and dependencies retain bundled licenses. GTA is not included.'}));
    autoUpdater.autoDownload=false;autoUpdater.autoInstallOnAppQuit=false;autoUpdater.allowDowngrade=false;
    autoUpdater.on('checking-for-update',()=>{update={phase:'checking'};publish();});
    autoUpdater.on('update-available',info=>{update={phase:'available',version:info.version};publish();});
    autoUpdater.on('update-not-available',()=>{update={phase:'current'};publish();});
    autoUpdater.on('download-progress',p=>{update={phase:'downloading',percent:Math.round(p.percent),bytesPerSecond:p.bytesPerSecond,transferred:p.transferred,total:p.total};publish();});
    autoUpdater.on('update-downloaded',()=>{update={phase:'ready'};publish();});
    autoUpdater.on('error',()=>{update={phase:'error',code:'UPDATE_FAILED'};publish();});
    handle('updates',async()=>{if(!app.isPackaged)throw Error('UPDATE_REQUIRES_INSTALLED_BUILD');if(active()||maintenance||updateBusy)throw Error('GAME_OR_MAINTENANCE_ACTIVE');updateBusy=true;try{autoUpdater.allowPrerelease=store.data.settings.channel==='beta';autoUpdater.channel=store.data.settings.channel==='beta'?'beta':'latest';await autoUpdater.checkForUpdates();return update;}finally{updateBusy=false;}});
    handle('download',async()=>{if(active()||maintenance||updateBusy||update.phase!=='available')throw Error('UPDATE_NOT_AVAILABLE_OR_BUSY');updateBusy=true;try{await autoUpdater.downloadUpdate();return update;}finally{updateBusy=false;}});
    // Full rollback and Windows install/upgrade are NOT yet validated. Do not offer an unsafe action.
    handle('install',async()=>{throw Error('UPDATE_INSTALL_BLOCKED_PENDING_WINDOWS_RECOVERY_TESTS');});
    win.on('close',e=>{if(active()&&!closing){e.preventDefault();note('CLOSE_GAME_BEFORE_EXIT');}});
    await win.loadFile(path.join(__dirname,'ui/index.html'));
  }).catch(()=>{dialog.showErrorBox('XMP','STARTUP_FAILED — configuration has not been deleted.');app.quit();});
  app.on('before-quit',e=>{if(active()&&!closing){e.preventDefault();note('CLOSE_GAME_BEFORE_EXIT');}});
  app.on('window-all-closed',()=>{closing=true;servers.cancel();void client?.close();app.quit();});
}
