// tarfile.js - tar files made and read on the PC's side, for the tar tool's test, as GNU's tar and Windows's (bsdtar) do.
//   make(files, { long })  files: [name, bytes (null: a directory; { link }: a symbolic link)]; long: how a name of more
//                          than 100 characters is kept: 'ustar' (its header's prefix), 'gnu' (an L header before its own), 'pax'
//                          (an x header, with other things in it)
//   read(bytes)            [{ name, dir, bytes, time }], each header's sum, kind and room checked, and the end's two blocks
'use strict';

const BLOCK = 512, TIME = Date.UTC(2026, 11, 25, 13, 45) / 1000;

function header(name, { type = '0', size = 0, prefix = '', magic = 'ustar\x0000', link = '' }) {
  const h = Buffer.alloc(BLOCK), oct = (v, at, n) => h.write(v.toString(8).padStart(n - 1, '0') + '\0', at, 'latin1');
  h.write(name.slice(0, 100), 0, 'latin1'); oct(type === '5' ? 0o755 : 0o644, 100, 8); oct(1000, 108, 8); oct(1000, 116, 8);
  oct(size, 124, 12); oct(TIME, 136, 12); h.write('        ', 148); h.write(type, 156); h.write(link, 157, 'latin1');
  h.write(magic, 257, 'latin1'); h.write('someone', 265); h.write('somegroup', 297); h.write(prefix, 345, 'latin1');
  h.write(h.reduce((a, b) => a + b, 0).toString(8).padStart(6, '0') + '\0 ', 148, 'latin1');
  return h;
}
const padded = b => Buffer.concat([b, Buffer.alloc((BLOCK - b.length % BLOCK) % BLOCK)]);

function make(files, { long = 'ustar' } = {}) {
  const out = [], magic = long === 'gnu' ? 'ustar  \0' : 'ustar\x0000';
  for (const [n, bytes] of files) {
    const dir = bytes === null, link = bytes && bytes.link, name = dir ? n + '/' : n, size = dir || link ? 0 : bytes.length;
    const o = { type: dir ? '5' : link ? '2' : '0', size, magic, link: link || '' };
    let short = name;
    if (name.length > 100 && long === 'ustar') {
      const cut = name.indexOf('/', name.length - 101);
      o.prefix = name.slice(0, cut); short = name.slice(cut + 1);
    } else if (name.length > 100 && long === 'gnu') out.push(header('././@LongLink', { type: 'L', size: name.length + 1, magic }), padded(Buffer.from(name + '\0', 'latin1')));
    else if (long === 'pax') {
      const rec = (k, v) => { let l = k.length + v.length + 3; l += String(l + String(l).length).length; return l + ' ' + k + '=' + v + '\n'; };
      const x = Buffer.from(rec('mtime', TIME + '.25') + (name.length > 100 ? rec('path', name) : '') + rec('LIBARCHIVE.creationtime', '1.5'), 'latin1');
      out.push(header('PaxHeader/' + n.slice(-60), { type: 'x', size: x.length }), padded(x));
    }
    out.push(header(short, o));
    if (size) out.push(padded(bytes));
  }
  out.push(Buffer.alloc(BLOCK * 2));
  const all = Buffer.concat(out);                             // (To 10K, as they do)
  return Buffer.concat([all, Buffer.alloc((10240 - all.length % 10240) % 10240)]);
}

function read(b) {
  const out = [], str = (at, n) => b.toString('latin1', at, at + n).replace(/\0.*$/s, ''), oct = (at, n) => parseInt(str(at, n).trim() || '0', 8);
  let at = 0;
  for (; at < b.length && b[at]; ) {
    const sum = b.subarray(at, at + BLOCK).reduce((a, v, i) => a + (i >= 148 && i < 156 ? 32 : v), 0);
    if (oct(at + 148, 8) !== sum) throw new Error('a header\'s sum at ' + at);
    if (b.toString('latin1', at + 257, at + 265) !== 'ustar\x0000') throw new Error('a header\'s magic at ' + at);
    const type = str(at + 156, 1), size = oct(at + 124, 12), prefix = str(at + 345, 155), name = (prefix ? prefix + '/' : '') + str(at, 100);
    if (type !== '0' && type !== '5') throw new Error(name + ': its kind: ' + type);
    if ((type === '5') !== name.endsWith('/')) throw new Error(name + ': a / at its end, or none');
    const bytes = b.subarray(at + BLOCK, at + BLOCK + size), room = Math.ceil(size / BLOCK) * BLOCK;
    if (b.subarray(at + BLOCK + size, at + BLOCK + room).some(v => v)) throw new Error(name + ': more than 0s after it');
    out.push({ name, dir: type === '5', bytes, time: oct(at + 136, 12) });
    at += BLOCK + room;
  }
  if (b.length !== at + 2 * BLOCK || b.subarray(at).some(v => v)) throw new Error('its end isn\'t two blocks of 0s');
  return out;
}

module.exports = { make, read, TIME };
