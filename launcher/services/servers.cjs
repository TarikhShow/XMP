'use strict';
const {parseMaster}=require('../core.cjs');
class PublicProvider {
  constructor(fetcher=fetch){this.fetcher=fetcher;}
  async list(signal){
    const response=await this.fetcher('https://master.multitheftauto.com/ase/mta/',{signal});
    if(!response.ok)throw Error('DIRECTORY_HTTP_'+response.status);
    let total=0;const chunks=[];
    for await(const chunk of response.body){total+=chunk.length;if(total>16*1024*1024)throw Error('DIRECTORY_TOO_LARGE');chunks.push(Buffer.from(chunk));}
    return parseMaster(Buffer.concat(chunks)).map(row=>({...row,compatibility:'Unknown',ping:null}));
  }
}
class Servers {
  constructor(provider=new PublicProvider()){this.provider=provider;this.rows=[];this.receivedAt=null;this.error=null;this.pending=null;}
  snapshot(){return {rows:this.rows,receivedAt:this.receivedAt,error:this.error,stale:!!this.receivedAt&&!!this.error};}
  async refresh(){
    if(this.pending)return this.pending;
    this.controller=new AbortController();this.timer=setTimeout(()=>this.controller.abort(),15000);
    this.pending=(async()=>{try{this.rows=await this.provider.list(this.controller.signal);this.receivedAt=Date.now();this.error=null;}catch(e){this.error=e.name==='AbortError'?'DIRECTORY_CANCELLED':'DIRECTORY_UNAVAILABLE';}finally{clearTimeout(this.timer);this.pending=null;}return this.snapshot();})();
    return this.pending;
  }
  cancel(){this.controller?.abort();}
}
module.exports={PublicProvider,Servers};
