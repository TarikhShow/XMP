const {contextBridge,ipcRenderer}=require('electron');
contextBridge.exposeInMainWorld('xmp',Object.freeze(Object.fromEntries(
 ['state','servers','connect','favorite','updates','download','install','licenses'].map(key=>[key,(value)=>ipcRenderer.invoke(key,value)])
)));
