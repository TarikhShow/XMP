'use strict';
const {app,BrowserWindow,ipcMain,dialog}=require('electron');
const {autoUpdater}=require('electron-updater');
const fs=require('node:fs/promises'), path=require('node:path'), {spawn}=require('node:child_process');
const {address,parseMaster}=require('./core.cjs');
let win, config={favorites:[]}, update={phase:'idle'}, busy=false, cache=null, fetching=null;
const file=()=>path.join(app.getPath('userData'),'preferences.json');
async function save(){await fs.writeFile(file(),JSON.stringify(config,null,2));}
const engine=()=>app.isPackaged?path.join(process.resourcesPath,'engine','Multi Theft Auto.exe'):path.resolve(__dirname,'../upstream/InstallFiles/Multi Theft Auto.exe');
function handle(name,fn){ipcMain.handle(name,async(event,value)=>{
 if(event.sender!==win.webContents || event.senderFrame!==win.webContents.mainFrame) throw Error('Forbidden');
 try{return {ok:true,data:await fn(value)};}catch(e){return {ok:false,error:e.message};}
});}
if(!app.requestSingleInstanceLock()){app.quit();}else{
app.on('second-instance',()=>{if(win){if(win.isMinimized())win.restore();win.focus();}});
app.whenReady().then(async()=>{
 try{const c=JSON.parse(await fs.readFile(file(),'utf8'));config.favorites=Array.isArray(c.favorites)?c.favorites.slice(0,500).flatMap(v=>{try{return [address(v)];}catch{return [];}}):[];}catch{}
 win=new BrowserWindow({width:1280,height:840,minWidth:940,minHeight:680,title:'XMP',backgroundColor:'#0c0e11',autoHideMenuBar:true,webPreferences:{preload:path.join(__dirname,'preload.cjs'),contextIsolation:true,nodeIntegration:false,sandbox:true}});
 win.webContents.setWindowOpenHandler(()=>({action:'deny'}));
 win.webContents.on('will-navigate',e=>e.preventDefault());
 handle('state',async()=>({version:app.getVersion(),favorites:config.favorites,update,engineInstalled:await fs.access(engine()).then(()=>true,()=>false)}));
 handle('favorite',async value=>{const a=address(value);config.favorites=config.favorites.includes(a)?config.favorites.filter(v=>v!==a):[...config.favorites,a].slice(-500);await save();return config.favorites;});
 handle('servers',async()=>{
   if(cache && Date.now()-cache.time<60000)return cache.rows;
   if(fetching)return fetching;
   fetching=(async()=>{
    const res=await fetch('https://master.multitheftauto.com/ase/mta/',{signal:AbortSignal.timeout(15000)});
    if(!res.ok)throw Error(`سرویس سرورها پاسخ نداد (${res.status}).`);
    const chunks=[];let size=0;
    for await(const chunk of res.body){size+=chunk.length;if(size>16*1024*1024)throw Error('فهرست بیش از حد بزرگ است.');chunks.push(chunk);}
    const rows=parseMaster(Buffer.concat(chunks));cache={time:Date.now(),rows};return rows;
   })();
   try{return await fetching;}finally{fetching=null;}
 });
 handle('connect',async value=>{
   const a=value?address(value):null;
   if(busy)throw Error('درخواست اجرا در حال انجام است.');
   busy=true;
   try{
    await fs.access(engine()).catch(()=>{throw Error('موتور بازی نصب نیست؛ نسخه کامل XMP را نصب کن.');});
    await new Promise((resolve,reject)=>{
      const child=spawn(engine(),a?[`mtasa://${a}`]:[],{cwd:path.dirname(engine()),detached:true,stdio:'ignore',shell:false});
      child.once('error',reject);child.once('spawn',()=>{child.unref();resolve();});
    });
    return 'درخواست اجرا به موتور ارسال شد؛ اتصال نهایی داخل بازی انجام می‌شود.';
   }finally{setTimeout(()=>{busy=false;},3000);}
 });
 autoUpdater.autoDownload=false;autoUpdater.autoInstallOnAppQuit=false;
 autoUpdater.on('checking-for-update',()=>{update={phase:'checking'};});
 autoUpdater.on('update-available',info=>{update={phase:'available',version:info.version};});
 autoUpdater.on('update-not-available',()=>{update={phase:'current'};});
 autoUpdater.on('download-progress',p=>{update={phase:'downloading',percent:Math.round(p.percent)};});
 autoUpdater.on('update-downloaded',()=>{update={phase:'ready'};});
 autoUpdater.on('error',e=>{update={phase:'error',message:e.message};});
 handle('updates',async()=>{if(!app.isPackaged)throw Error('آپدیت فقط در نسخه نصب‌شده فعال است.');if(['checking','downloading','ready'].includes(update.phase))return update;await autoUpdater.checkForUpdates();return update;});
 handle('download',async()=>{if(update.phase!=='available')throw Error('آپدیتی برای دانلود انتخاب نشده.');await autoUpdater.downloadUpdate();return update;});
 handle('install',async()=>{if(update.phase!=='ready')throw Error('دانلود هنوز آماده نیست.');const answer=await dialog.showMessageBox(win,{type:'question',buttons:['انصراف','بستن و نصب'],defaultId:0,cancelId:0,title:'نصب آپدیت XMP',message:'قبل از ادامه بازی را کاملاً ببند. لانچر برای نصب آپدیت بسته می‌شود.'});if(answer.response===1)autoUpdater.quitAndInstall();});
 handle('licenses',async()=>{await dialog.showMessageBox(win,{title:'مجوزهای XMP',message:'XMP is a modified build of Multi Theft Auto: San Andreas, licensed under GPLv3. Not affiliated with the MTA team or Rockstar Games. Engine source: github.com/multitheftauto/mtasa-blue; modifications and corresponding build source: github.com/TarikhShow/XMP. See LICENSE-engine.txt in the installed resources. Electron and other dependencies retain their bundled licenses.'});});
 await win.loadFile(path.join(__dirname,'ui/index.html'));
});
app.on('window-all-closed',()=>app.quit());
}
