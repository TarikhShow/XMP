'use strict';
const net = require('node:net');
const os = require('node:os');
const path = require('node:path');
const {randomBytes, timingSafeEqual} = require('node:crypto');
const {EventEmitter} = require('node:events');
const EVENTS = new Set(['heartbeat','engineReady','connecting','loading','connected','disconnected','exiting','connectionFailed','gameInitialized','resourceLoading']);
function validate(message, session, token) {
  if (!message || message.v !== 1 || message.session !== session || typeof message.token !== 'string' || message.token.length !== token.length) return false;
  if (Buffer.byteLength(message.token) !== Buffer.byteLength(token) || !timingSafeEqual(Buffer.from(message.token), Buffer.from(token))) return false;
  return (!['gameInitialized','resourceLoading'].includes(message.event) || message.source === 'game') && EVENTS.has(message.event) && ['core','game'].includes(message.source) && Number.isSafeInteger(message.epoch) && message.epoch > 0 && Number.isSafeInteger(message.seq) && message.seq > 0 && Number.isSafeInteger(message.pid) && message.pid > 0 && message.pid <= 0xffffffff &&
    (message.code === undefined || (typeof message.code === 'string' && /^[a-zA-Z0-9_-]{1,64}$/.test(message.code))) &&
    (message.address === undefined || (typeof message.address === 'string' && message.address.length <= 260));
}
class Bridge extends EventEmitter {
  constructor(session) {
    super(); this.session = session; this.token = randomBytes(32).toString('hex'); this.closed = false;
    this.endpoint = process.platform === 'win32' ? String.raw`\\.\pipe\xmp-${randomBytes(16).toString('hex')}` : path.join(os.tmpdir(), `xmp-${randomBytes(16).toString('hex')}.sock`);
    this.sequences = new Map(); this.sockets = new Set(); this.pid = null;
  }
  async listen() {
    this.server = net.createServer(socket => {
      if (this.sockets.size >= 8) { socket.destroy(); return; }
      this.sockets.add(socket); let data = Buffer.alloc(0), done = false;
      socket.setTimeout(2000, () => socket.destroy());
      socket.on('error', () => {});
      socket.on('close', () => this.sockets.delete(socket));
      socket.on('data', chunk => {
        if (done || data.length + chunk.length > 4096) { socket.destroy(); return; }
        data = Buffer.concat([data, chunk]); const end = data.indexOf(10); if (end < 0) return;
        done = true;
        try {
          const m = JSON.parse(data.subarray(0,end).toString('utf8'));
          if (!validate(m,this.session,this.token) || (this.pid !== null && m.pid !== this.pid)) { socket.destroy(); return; }
          const key = `${m.source}:${m.epoch}`;
          if (!this.sequences.has(key) && this.sequences.size >= 32) { socket.destroy(); return; }
          const previous = this.sequences.get(key) || 0;
          if (m.seq <= previous) { socket.destroy(); return; }
          this.pid = m.pid; this.sequences.set(key,m.seq);
          const {token: _secret, ...safe} = m; this.emit('message',safe);
        } catch { /* Invalid or unauthenticated frames cannot change state. */ }
        socket.end();
      });
    });
    await new Promise((resolve,reject) => { this.server.once('error',reject); this.server.listen(this.endpoint,resolve); });
    this.server.on('error', () => this.emit('unavailable'));
  }
  environment() { return {XMP_BRIDGE_PIPE:this.endpoint, XMP_BRIDGE_SESSION:this.session, XMP_BRIDGE_TOKEN:this.token}; }
  async close() {
    if (this.closed) return; this.closed = true;
    for (const socket of this.sockets) socket.destroy();
    if (this.server?.listening) await new Promise(resolve => this.server.close(resolve));
  }
}
module.exports = {Bridge, validate};
