'use strict';
const { isIP } = require('node:net');
function address(value) {
  if (typeof value !== 'string' || value.length > 260) throw Error('آدرس معتبر وارد کن.');
  const match = /^(?:mtasa:\/\/)?([a-zA-Z0-9.-]+):(\d{1,5})\/?$/.exec(value.trim());
  if (!match) throw Error('فرمت آدرس: host:port');
  const [, host, p] = match; const port = Number(p);
  if (/^[0-9.]+$/.test(host) && !isIP(host)) throw Error('INVALID_IP');
  if (port < 1 || port > 65535 || (!isIP(host) && !/^(?=.{1,253}$)(?:[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?\.)*[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?$/.test(host))) throw Error('آدرس یا پورت معتبر نیست.');
  return `${host.toLowerCase()}:${port}`;
}
// Only published master-list addresses are consumed. No UDP scanning/probing.
// Layout matches pinned upstream CRemoteMasterServer::ParseListVer0/Ver2.
function parseMaster(b) {
  if (!Buffer.isBuffer(b) || b.length < 2 || b.length > 16 * 1024 * 1024) throw Error('پاسخ فهرست سرورها معتبر نیست.');
  let count = b.readUInt16BE(0), pos = 2; const rows = [];
  if (count === 0 && b.length === 2) return rows;
  if (count === 0) {
    if (b.length < 20 || b.readUInt16BE(2) !== 2 || b.readUInt32BE(b.length-4) !== 0x12345679) throw Error('نسخه فهرست پشتیبانی نمی‌شود.');
    count = b.readUInt32BE(12); pos = 16;
    if (count > 100000) throw Error('فهرست بیش از حد بزرگ است.');
    for (let i=0; i<count; i++) {
      if (pos+8 > b.length-4) throw Error('فهرست ناقص است.');
      const len=b.readUInt16BE(pos);
      if (len<8 || pos+len>b.length-4) throw Error('رکورد سرور معتبر نیست.');
      const host=[...b.subarray(pos+2,pos+6)].reverse().join('.'), port=b.readUInt16BE(pos+6);
      const flags=b.readUInt32BE(4), row={address:`${host}:${port}`};
      let cursor=pos+8;const end=pos+len;
      function u16(){if(cursor+2>end)throw Error('رکورد ناقص است.');const v=b.readUInt16BE(cursor);cursor+=2;return v;}
      function str(){if(cursor>=end)throw Error('رکورد ناقص است.');const n=b[cursor++];if(cursor+n>end)throw Error('رشته ناقص است.');const v=b.toString('utf8',cursor,cursor+n).replace(/#[a-fA-F0-9]{6}/g,'');cursor+=n;return v;}
      if(flags&4)row.players=u16();
      if(flags&8)row.capacity=u16();
      if(flags&16)str();
      if(flags&32)row.name=str();
      if(flags&64)row.mode=str();
      if(flags&128)row.map=str();
      if(flags&256)row.version=str();
      if (port) rows.push(row);
      pos+=len;
    }
  } else {
    if (b.length !== 2+count*6) throw Error('فهرست ناقص است.');
    for (let i=0;i<count;i++,pos+=6) {
      const port=b.readUInt16BE(pos+4)-123;
      if(port>0) rows.push({address:`${[...b.subarray(pos,pos+4)].join('.')}:${port}`});
    }
  }
  return [...new Map(rows.map(s=>[s.address,s])).values()];
}
module.exports={address,parseMaster};
