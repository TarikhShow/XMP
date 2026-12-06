const {test}=require('node:test');const assert=require('node:assert/strict');const {EventEmitter}=require('node:events');const net=require('node:net');
const {Client}=require('../services/client.cjs');const {Bridge}=require('../services/bridge.cjs');
function setup(){let clock=100,live=true;const child=new EventEmitter(),bridge=new EventEmitter();bridge.listen=async()=>{};bridge.close=async()=>{};bridge.environment=()=>({});const client=new Client({executable:'/engine/client.exe',preflight:async()=>{},launch:()=>child,createBridge:()=>bridge,now:()=>clock,alive:()=>live});return {client,child,bridge,advance:()=>clock+=40000,die:()=>live=false};}
test('spawn is not engine ready; authenticated lifecycle is separate from bootstrap exit',async()=>{const s=setup();await s.client.start('example.org:22003');s.child.emit('spawn');assert.equal(s.client.state.phase,'Launching');const emit=(event,source='core',extra={})=>s.bridge.emit('message',{session:s.client.state.session,pid:4242,event,source,...extra});emit('engineReady');assert.equal(s.client.state.phase,'EngineReady');s.child.emit('exit',0);assert.equal(s.client.state.phase,'EngineReady');emit('connecting','core',{address:'example.org:22003'});emit('loading');assert.equal(s.client.state.phase,'Loading');emit('connected','core');assert.equal(s.client.state.phase,'Loading');let connected=0;s.client.on('connected',()=>connected++);emit('connected','game');assert.equal(connected,1);assert.equal(s.client.state.phase,'Connected');await assert.rejects(s.client.start(),/CLIENT_ACTIVE/);emit('disconnected','game');assert.equal(s.client.state.phase,'Disconnected');emit('exiting');s.die();s.client.check();assert.equal(s.client.state.phase,'Exited');await s.client.close();});
test('silence remains unknown and locked; unannounced process death is not claimed as proven crash',async()=>{const s=setup();await s.client.start();s.bridge.emit('message',{session:s.client.state.session,pid:99,event:'engineReady',source:'core'});s.advance();s.client.check();assert.equal(s.client.state.phase,'StateUnknown');assert.equal(s.client.snapshot().active,true);s.die();s.client.check();assert.equal(s.client.state.phase,'UnexpectedExit');await s.client.close();});
test('preflight failure never spawns',async()=>{const c=new Client({executable:'x',preflight:async()=>{throw Error('MISSING_FILES');},launch:()=>assert.fail()});await assert.rejects(c.start(),/MISSING_FILES/);assert.equal(c.state.phase,'LaunchFailed');assert.equal(c.locked,false);});
test('local socket integration: forged credentials and replay cannot advance state',async()=>{const bridge=new Bridge('test-session');await bridge.listen();const accepted=[];bridge.on('message',m=>accepted.push(m));const send=m=>new Promise((resolve,reject)=>{const s=net.connect(bridge.endpoint,()=>s.end(JSON.stringify(m)+'\n'));s.on('error',reject);s.on('close',resolve);});const m={v:1,epoch:1,session:'test-session',token:bridge.token,pid:42,source:'core',seq:1,event:'engineReady'};await send({...m,token:'0'.repeat(64)});await send(m);await send(m);await send({...m,seq:2,pid:43});assert.equal(accepted.length,1);assert.equal(accepted[0].token,undefined);await bridge.close();});
test('real child-process and local socket integration with an explicitly simulated engine',async t=>{
 const {spawn}=require('node:child_process'),path=require('node:path');
 const phases=[],history=[];
 const client=new Client({executable:process.execPath,preflight:async()=>{},launch:(_exe,_args,options)=>spawn(process.execPath,[path.join(__dirname,'fixtures/engine-simulator.cjs')],options)});
 t.after(async()=>{if(client.child&&client.child.exitCode===null)client.child.kill();await client.close();});
 const ended=new Promise((resolve,reject)=>{const timeout=setTimeout(()=>reject(Error('SIMULATOR_TIMEOUT')),5000);client.on('state',s=>{phases.push(s.phase);if(s.phase==='Exited'){clearTimeout(timeout);resolve();}if(s.phase==='LaunchFailed'){clearTimeout(timeout);reject(Error(s.code));}});});
 client.on('connected',v=>history.push(v));await client.start('fixture.invalid:22003');await ended;
 for(const phase of ['Validating','Launching','EngineReady','Connecting','Loading','Connected','Disconnected','Exited'])assert.ok(phases.includes(phase),phase);
 assert.equal(history.length,1);assert.equal(client.locked,false);
});
test('protocol schema rejects wrong versions, invalid sequence and Unicode credential length tricks',()=>{const {validate}=require('../services/bridge.cjs');const m={v:1,epoch:1,session:'s',token:'a'.repeat(64),source:'core',seq:1,pid:1,event:'heartbeat'};assert.equal(validate(m,'s',m.token),true);for(const change of [{v:2},{seq:0},{event:'executeShell'},{epoch:-1},{source:'server-resource'},{token:'é'.repeat(64)}])assert.equal(validate({...m,...change},'s',m.token),false);});
test('oversized unauthenticated frame is closed without dispatch',async()=>{const bridge=new Bridge('large-test');await bridge.listen();let count=0;bridge.on('message',()=>count++);await new Promise(resolve=>{const s=net.connect(bridge.endpoint,()=>s.end('x'.repeat(5000)+'\n'));s.on('error',()=>{});s.on('close',resolve);});assert.equal(count,0);await bridge.close();});
test('SIMULATED: native initialization/resource observations never assert gameplay or resource completion',async t=>{
 const s=setup();t.after(()=>s.client.close());await s.client.start('example.org:22003');
 const emit=(event,source='game')=>s.bridge.emit('message',{session:s.client.state.session,pid:4242,event,source});
 emit('gameInitialized','core');assert.equal(s.client.state.gameInitializedAt,undefined);
 emit('gameInitialized');assert.equal(s.client.state.gameInitializedAt,100);assert.equal(s.client.state.phase,'Launching');
 emit('resourceLoading');assert.equal(s.client.state.resourceQueueObservedAt,100);assert.equal(s.client.state.phase,'Launching');
 emit('connecting','core');emit('connected');assert.equal(s.client.state.phase,'Connected');
 s.advance();emit('resourceLoading');assert.equal(s.client.state.phase,'Connected');assert.equal(s.client.state.resourceQueueObservedAt,40100);
 await s.client.finish('Exited');await s.client.start();assert.equal(s.client.state.gameInitializedAt,undefined);assert.equal(s.client.state.resourceQueueObservedAt,undefined);
});
test('SIMULATED: additive v1 game observations require authenticated game source',()=>{
 const {validate}=require('../services/bridge.cjs');const token='a'.repeat(64);
 const base={v:1,epoch:1,session:'s',token,source:'game',seq:1,pid:1};
 for(const event of ['gameInitialized','resourceLoading']){
  assert.equal(validate({...base,event},'s',token),true);
  assert.equal(validate({...base,event,source:'core'},'s',token),false);
  assert.equal(validate({...base,event,token:'b'.repeat(64)},'s',token),false);
 }
});
