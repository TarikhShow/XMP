'use strict';
const {contextBridge,ipcRenderer}=require('electron');
const methods=['state','servers','cancelServers','connect','quickLaunch','favorite','settings','chooseGta','validate','recoverSession','repair','diagnostics','exportDiagnostics','metrics','updates','download','licenses'];
const api=Object.fromEntries(methods.map(name=>[name,value=>ipcRenderer.invoke(name,value)]));
api.subscribe=callback=>{
  if(typeof callback!=='function')throw Error('CALLBACK_REQUIRED');
  const listener=(_event,value)=>callback(value);ipcRenderer.on('xmp:state',listener);
  return ()=>ipcRenderer.removeListener('xmp:state',listener);
};
contextBridge.exposeInMainWorld('xmp',Object.freeze(api));
