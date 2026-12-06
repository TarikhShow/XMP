'use strict';
// Linux service microbenchmark, not a measurement of Electron or GTA FPS.
const fs=require('node:fs');const {performance}=require('node:perf_hooks');const {parseMaster}=require('../launcher/core.cjs');
const count=1000,loops=1000,buffer=Buffer.alloc(2+count*6);buffer.writeUInt16BE(count,0);
for(let i=0;i<count;i++){const p=2+i*6;buffer.set([127,0,Math.floor(i/250),i%250+1],p);buffer.writeUInt16BE(22126,p+4);}
const before=process.memoryUsage(),cpu=process.cpuUsage(),start=performance.now();
for(let i=0;i<loops;i++){if(parseMaster(buffer).length!==count)throw Error('BENCHMARK_FIXTURE_ERROR');}
const elapsed=performance.now()-start,usage=process.cpuUsage(cpu),after=process.memoryUsage();
const result={scope:'Synthetic Node server-parser microbenchmark on this Linux sandbox; not Electron idle CPU/RAM or low-end hardware acceptance',recordsPerParse:count,iterations:loops,elapsedMS:elapsed,cpuUserMS:usage.user/1000,cpuSystemMS:usage.system/1000,rssBefore:before.rss,rssAfter:after.rss,heapBefore:before.heapUsed,heapAfter:after.heapUsed,artworkBytes:Object.fromEntries(['low','balanced','high'].map(k=>[k,fs.statSync(`launcher/ui/assets/scene-${k}.jpg`).size])),liteArtworkBytes:0};
fs.writeFileSync('docs/beta/evidence/service-benchmark.json',JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result,null,2));
