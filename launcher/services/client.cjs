'use strict';
const {EventEmitter} = require('node:events');
const {randomUUID} = require('node:crypto');
const {spawn} = require('node:child_process');
const path = require('node:path');
const {Bridge} = require('./bridge.cjs');
const {address} = require('../core.cjs');
const TERMINAL = new Set(['Idle','Exited','LaunchFailed','UnexpectedExit']);
class Client extends EventEmitter {
  constructor({executable, preflight, createBridge = id => new Bridge(id), launch = spawn, now = Date.now, alive = pid => {try {process.kill(pid,0); return true;} catch(e) {return e.code !== 'ESRCH';}}}) {
    super(); Object.assign(this,{executable,preflight,createBridge,launch,now,alive}); this.state = {phase:'Idle',session:null}; this.timer = null; this.locked = false;
  }
  snapshot() {return {...this.state, active:this.locked, pid:this.enginePid||null};}
  set(phase, extra = {}) {this.state = {...this.state,...extra,phase,changedAt:this.now()}; this.emit('state',this.snapshot());}
  async start(target) {
    if (this.locked) throw Error('CLIENT_ACTIVE');
    const normalized = target ? address(target) : null;
    this.locked = true; this.lastHeartbeat = null; this.enginePid = null; this.normalExit = false; this.parentExited = false;
    this.state = {phase:'Idle',session:randomUUID(),target:normalized,connectedAt:null,code:null};
    this.set('Validating');
    try {
      await this.preflight();
      this.bridge = this.createBridge(this.state.session);
      this.bridge.on('message', m => this.receive(m)); this.bridge.on('unavailable', () => this.set('StateUnknown',{code:'BRIDGE_UNAVAILABLE'}));
      await this.bridge.listen(); this.startedAt = this.now(); this.set('Launching');
      const child = this.launch(this.executable,normalized?[`mtasa://${normalized}`]:[],{cwd:path.dirname(this.executable),stdio:'ignore',windowsHide:false,shell:false,env:{...process.env,...this.bridge.environment()}});
      this.child = child;const session = this.state.session;
      child.once('spawn', () => {this.emit('process-started',{session:this.state.session});});
      child.once('error', () => {if(this.state.session!==session||!this.locked)return;void this.finish('LaunchFailed','SPAWN_FAILED');});
      child.once('exit', (code,signal) => {
        if(this.state.session!==session||!this.locked)return;
        this.parentExited = true;
        // The bootstrap process may hand off to GTA; its exit is NOT game exit.
        if (!this.enginePid) this.set('StateUnknown',{code:'BOOTSTRAP_EXITED'});
        else this.check();
      });
      this.timer = setInterval(() => this.check(),1000); this.timer.unref?.();
      return this.snapshot();
    } catch(e) {await this.finish('LaunchFailed',e.code || e.message || 'LAUNCH_FAILED'); throw e;}
  }
  receive(m) {
    if (!this.locked || m.session !== this.state.session) return;
    if (this.enginePid && this.enginePid !== m.pid) return;
    this.enginePid = m.pid; this.lastHeartbeat = this.now();
    const event = m.event;
    if (event === 'heartbeat') return;
    // Observations only: resource queues can also start during gameplay.
    // Neither event asserts successful joining or completion of all resources.
    if (event === 'gameInitialized' || event === 'resourceLoading') {
      if (m.source !== 'game') return;
      const key = event === 'gameInitialized' ? 'gameInitializedAt' : 'resourceQueueObservedAt';
      this.state = {...this.state, [key]:this.now()}; this.emit('state',this.snapshot()); return;
    }
    if (event === 'engineReady') {if (['Launching','StateUnknown'].includes(this.state.phase)) this.set('EngineReady',{code:null}); return;}
    if (event === 'connecting') {
      let target = null; try {target = address(m.address);} catch {}
      this.endConnection(); this.set('Connecting',{target,code:null,connectedAt:null}); return;
    }
    if (event === 'loading') {if (this.state.phase !== 'Connected') this.set('Loading'); return;}
    if (event === 'connected') {
      // Only the game-world-ready hook may assert Connected; core flags are insufficient.
      if (m.source !== 'game' || !['Connecting','Loading','StateUnknown'].includes(this.state.phase)) return;
      this.set('Connected',{connectedAt:this.now(),code:null});
      if (this.state.target) this.emit('connected',{session:this.state.session,address:this.state.target,connectedAt:this.state.connectedAt}); return;
    }
    if (event === 'connectionFailed') {this.endConnection(); this.set('ConnectionFailed',{code:m.code||'NETWORK_ERROR',connectedAt:null}); return;}
    if (event === 'disconnected') {if (['Connected','Loading','Connecting','StateUnknown'].includes(this.state.phase)) {this.endConnection(); this.set('Disconnected',{connectedAt:null});} return;}
    if (event === 'exiting') {this.normalExit = true; this.endConnection(); this.set('StateUnknown',{code:'EXIT_REQUESTED',connectedAt:null});}
  }
  endConnection() {if (this.state.connectedAt) this.emit('session-ended',{session:this.state.session,endedAt:this.now()});}
  check() {
    if (!this.locked) return;
    if (this.enginePid && !this.alive(this.enginePid)) {void this.finish(this.normalExit?'Exited':'UnexpectedExit',this.normalExit?null:'PROCESS_LOST'); return;}
    if (this.state.phase === 'Launching' && this.now()-this.startedAt > 30000) {this.set('StateUnknown',{code:'ENGINE_READY_TIMEOUT'});return;}
    const baseline = this.lastHeartbeat ?? this.startedAt;
    if (this.now()-baseline > (this.enginePid?8000:30000) && this.state.phase !== 'StateUnknown') this.set('StateUnknown',{code:'BRIDGE_SILENT'});
    // Unknown is deliberately locked: no auto-relaunch or update over an unobserved game.
  }
  async finish(phase,code=null) {
    clearInterval(this.timer); this.timer=null; this.endConnection(); this.locked=false;
    this.set(phase,{code,connectedAt:null}); await this.bridge?.close();
  }
  async close() {clearInterval(this.timer); await this.bridge?.close(); /* Does not terminate the game. */}
}
module.exports = {Client, TERMINAL};
