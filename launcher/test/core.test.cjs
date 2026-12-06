const {test}=require('node:test');const assert=require('node:assert/strict');const {address,parseMaster}=require('../core.cjs');
test('normalizes direct connections',()=>{assert.equal(address('mtasa://Example.com:22003/'),'example.com:22003');});
test('rejects shell args, schemes, out of range and invalid hosts',()=>{for(const s of ['x:0','x:65536','https://x:22003','x:22003 --flag','x;calc:22','-x:22','a..b:22'])assert.throws(()=>address(s));});
test('reads v0 query ports as game ports',()=>{const b=Buffer.from([0,1,127,0,0,1,0,0]);b.writeUInt16BE(22126,6);assert.deepEqual(parseMaster(b),[{address:'127.0.0.1:22003'}]);});
test('reads bounded v2 records',()=>{const b=Buffer.alloc(28);b.writeUInt16BE(2,2);b.writeUInt32BE(1,12);b.writeUInt16BE(8,16);b.set([1,0,0,127],18);b.writeUInt16BE(22003,22);b.writeUInt32BE(0x12345679,24);assert.equal(parseMaster(b)[0].address,'127.0.0.1:22003');b.writeUInt16BE(500,16);assert.throws(()=>parseMaster(b));});
test('rejects malformed lists',()=>{for(const b of [Buffer.alloc(0),Buffer.from([1,0]),Buffer.alloc(20)])assert.throws(()=>parseMaster(b));});
test('decodes network-order metadata and byte-length strings',()=>{const b=Buffer.alloc(36);b.writeUInt16BE(2,2);b.writeUInt32BE(4|8|32,4);b.writeUInt32BE(1,12);b.writeUInt16BE(16,16);b.set([4,3,2,1],18);b.writeUInt16BE(22003,22);b.writeUInt16BE(12,24);b.writeUInt16BE(64,26);b[28]=3;b.write('XMP',29);b.writeUInt32BE(0x12345679,32);assert.deepEqual(parseMaster(b),[{address:'1.2.3.4:22003',players:12,capacity:64,name:'XMP'}]);});
test('empty directory is empty, not a fabricated server or parse failure',()=>assert.deepEqual(parseMaster(Buffer.from([0,0])),[]));
test('invalid dotted numeric host cannot masquerade as a DNS hostname',()=>assert.throws(()=>address('999.999.999.999:22003')));
