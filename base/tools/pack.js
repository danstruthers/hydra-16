// ****************************************************************************
// pack.js - compressed streams, and a compressed file's pieces, on the PC (docs/design/plans/COMPRESS.md; the Hydra's:
// kernel/pack.s, whose head has the form of a stream).  packer() makes a stream, unpacker() reads one, each a piece at a
// time; pack(bytes) and unpack(bytes) do a whole one.
//
//   const p = packer(); out(p.write(bytes)); ...; out(p.end());     each write's records at once: nothing's kept back
//   const u = unpacker(); out(u.write(bytes)); ...; u.end();        throws an Error (its .code 'EINVAL': not a compressed
//                                                                   stream; 'EIO': damaged, or cut short); u.over: its end
//                                                                   has come, u.rest the bytes after it
//   packPiece(bytes)            1 to 4,096 bytes, on their own (nothing before them to go back to): what a file's piece is
//                               on a disk (hydrafs.js).  As few as this form can: every way to cut them up is weighed
//   unpackPiece(bytes, n)       the n they were, or the first n (bytes past their end are let be: a piece fills whole blocks)
// The packer looks harder for matches than the Hydra's: its streams are a little shorter, and quicker to unpack.
// ****************************************************************************
'use strict';
const MAGIC = Buffer.from([0x48, 0x5a, 0x50, 1]);           // "HZP", 1
const RING = 4096, PIECE = 1024, HEADER = 6, RAW = 0x8000, MATCH_MIN = 3, MATCH_MAX = 255, LOOKS = 64;

const CRC = new Uint16Array(256).map((_, i) => {
  let c = i << 8;
  for (let k = 0; k < 8; k++) c = c & 0x8000 ? (c << 1) ^ 0x1021 : c << 1;
  return c;
});
const crc16 = (crc, bytes) => { for (const b of bytes) crc = ((crc << 8) & 0xffff) ^ CRC[(crc >> 8) ^ b]; return crc; };
const fail = (code, msg) => { throw Object.assign(new Error(msg), { code }); };

// The packed bytes at `bytes`, unpacked into ring from op to end (cut: the last match may go past it: there are more).
// OUT: how many there were
function decode(ring, op, end, bytes, cut = false) {
  let ip = 0, flags = 0;
  for (let items = 0; op < end; items++) {
    if (items % 8 === 0) flags = bytes[ip++];
    if (flags & (0x80 >> (items % 8))) {
      ring[op++] = bytes[ip++];
      continue;
    }
    const mp = bytes[ip] | ((bytes[ip + 1] & 0x0f) << 8);
    let n = (bytes[ip + 1] >> 4) + MATCH_MIN;
    ip += 2;
    if (n === 18) n += bytes[ip++];
    if (!(ip <= bytes.length) || (op + n > end && !cut)) fail('EIO', 'the bytes are damaged');
    for (let k = 0; k < n; k++) ring[op++] = ring[mp + k];
  }
  if (ip > bytes.length) fail('EIO', 'the bytes are damaged');
  return ip;
}

function packPiece(b) {
  const len = b.length, last = new Map(), prev = new Int32Array(len).fill(-1);
  const most = new Uint16Array(len), from = new Uint16Array(len);   // The longest match at each place, and where it is
  if (!len || len > RING) throw new Error('a piece is 1 to ' + RING + ' bytes');
  for (let i = 0; i + MATCH_MIN <= len; i++) {
    const k = b.readUIntLE(i, 3), max = Math.min(MATCH_MAX, len - i);
    let q = last.has(k) ? last.get(k) : -1;
    prev[i] = q;
    last.set(k, i);
    for (; q >= 0 && most[i] < max; q = prev[q]) {
      let n = MATCH_MIN;
      while (n < max && b[q + n] === b[i + n]) n++;
      if (n > most[i]) { most[i] = n; from[i] = q; }
    }
  }
  // The fewest bits from each place on: a plain byte 9, a match 17, a long one 25 (any length up to the longest will do)
  const cost = new Uint32Array(len + 1), take = new Uint16Array(len);
  for (let i = len - 1; i >= 0; i--) {
    cost[i] = 9 + cost[i + 1]; take[i] = 1;
    for (let n = MATCH_MIN; n <= most[i]; n++) {
      const c = (n < 18 ? 17 : 25) + cost[i + n];
      if (c < cost[i]) { cost[i] = c; take[i] = n; }
    }
  }
  const out = [];
  for (let i = 0, items = 0, flagAt = 0; i < len; i += take[i], items++) {
    if (items % 8 === 0) { flagAt = out.length; out.push(0); }
    if (take[i] === 1) { out[flagAt] |= 0x80 >> (items % 8); out.push(b[i]); continue; }
    const n = Math.min(take[i] - MATCH_MIN, 15);
    out.push(from[i] & 0xff, (from[i] >> 8) | (n << 4));
    if (n === 15) out.push(take[i] - 18);
  }
  return Buffer.from(out);
}

function unpackPiece(bytes, n) {
  const ring = Buffer.alloc(RING + 512);
  decode(ring, 0, n, bytes, n < RING);
  return Buffer.from(ring.subarray(0, n));
}

function packer() {
  const ring = Buffer.alloc(RING), prev = new Float64Array(RING).fill(-1), last = new Map();
  let at = 0, crc = 0xffff, begun = false;                  // (at: the stream's plain bytes so far)
  const key = p => (ring[p] << 16) | (ring[p + 1] << 8) | ring[p + 2];

  // A record of the ring's bytes from at to end: its packed bytes
  function record(end) {
    const out = [], lap = at - at % RING;
    let flags = 0, items = 0, flagAt = 0;
    const item = plain => {
      if (items % 8 === 0) { flagAt = out.length; out.push(0); }
      if (plain) out[flagAt] |= 0x80 >> (items % 8);
      items++;
    };
    const note = p => {                                     // Place p in its chain
      if (p + MATCH_MIN > end) return;
      const k = key(p % RING), q = last.get(k);
      prev[p % RING] = q === undefined ? -1 : q;
      last.set(k, p);
    };
    for (let p = at; p < end;) {
      let best = 0, from = 0;
      if (p + MATCH_MIN <= end) {
        // A match may lie before here in this lap of the ring, or in the last one past this record's end (where the
        // other end still has it), and never runs past the ring's
        let q = last.get(key(p % RING));
        for (let n = 0; n < LOOKS && q !== undefined && q >= 0 && q >= end - RING; n++) {
          const most = Math.min(MATCH_MAX, end - p, q < lap ? lap - q : MATCH_MAX);
          let k = 0;
          while (k < most && ring[(q % RING) + k] === ring[(p % RING) + k]) k++;
          if (k > best) { best = k; from = q % RING; if (k === MATCH_MAX) break; }
          const older = prev[q % RING];
          if (older >= q) break;
          q = older;
        }
      }
      if (best < MATCH_MIN) {
        item(true);
        out.push(ring[p % RING]);
        note(p++);
        continue;
      }
      item(false);
      const n = Math.min(best - MATCH_MIN, 15);
      out.push(from & 0xff, (from >> 8) | (n << 4));
      if (n === 15) out.push(best - 18);
      for (let k = 0; k < best; k++) note(p++);
    }
    return Buffer.from(out);
  }

  function frame(plain, packed, bytes) {
    const h = Buffer.alloc(HEADER);
    h.writeUInt16LE(plain, 0);
    h.writeUInt16LE(packed, 2);
    crc = crc16(crc16(crc, h.subarray(0, 4)), bytes);
    h.writeUInt16LE(crc, 4);
    const out = begun ? [h, bytes] : [MAGIC, h, bytes];
    begun = true;
    return Buffer.concat(out);
  }

  return {
    write(bytes) {
      const out = [];
      for (let i = 0; i < bytes.length;) {
        const n = Math.min(PIECE, RING - at % RING, bytes.length - i), plain = Buffer.from(bytes.subarray(i, i + n));
        plain.copy(ring, at % RING);
        const packed = record(at + n);
        out.push(packed.length < n ? frame(n, packed.length, packed) : frame(n, n | RAW, plain));
        at += n;
        i += n;
      }
      return Buffer.concat(out);
    },
    end: () => frame(0, 0, Buffer.alloc(0)),
  };
}

function unpacker() {
  // (Bytes past the ring's end: a damaged record's matches may run there; they're refused below)
  const ring = Buffer.alloc(RING + 512);
  let have = Buffer.alloc(0), at = 0, crc = 0xffff, begun = false;

  function record(plain, bytes) {
    if (decode(ring, at % RING, at % RING + plain, bytes) !== bytes.length) fail('EIO', 'the stream is damaged');
  }

  const u = {
    over: false,
    rest: Buffer.alloc(0),
    write(bytes) {
      const out = [];
      have = Buffer.concat([have, bytes]);
      const m = Math.min(have.length, MAGIC.length);
      if (!begun && !have.subarray(0, m).equals(MAGIC.subarray(0, m))) fail('EINVAL', 'not a compressed stream');
      if (!begun && m === MAGIC.length) { begun = true; have = have.subarray(m); }
      while (begun && !u.over && have.length >= HEADER) {
        const plain = have.readUInt16LE(0), packed = have.readUInt16LE(2), n = packed & ~RAW, raw = !!(packed & RAW);
        if (plain && (plain > PIECE || at % RING + plain > RING || !n || n > plain || (raw && n !== plain))) fail('EIO', 'the stream is damaged');
        const size = plain ? n : 0;
        if (have.length < HEADER + size) break;
        const body = have.subarray(HEADER, HEADER + size);
        crc = crc16(crc16(crc, have.subarray(0, 4)), body);
        if (crc !== have.readUInt16LE(4)) fail('EIO', 'the stream is damaged');
        have = have.subarray(HEADER + size);
        if (!plain) { u.over = true; break; }
        if (raw) body.copy(ring, at % RING); else record(plain, body);
        out.push(Buffer.from(ring.subarray(at % RING, at % RING + plain)));
        at += plain;
      }
      if (u.over) { u.rest = Buffer.concat([u.rest, have]); have = Buffer.alloc(0); }
      return Buffer.concat(out);
    },
    // No more to come.  (No bytes at all: an empty stream)
    end() { if (!u.over && (begun || have.length)) fail('EIO', "the stream's end is missing"); },
  };
  return u;
}

function pack(bytes) { const p = packer(); return Buffer.concat([p.write(bytes), p.end()]); }
function unpack(bytes) { const u = unpacker(), out = u.write(bytes); u.end(); return out; }

module.exports = { packer, unpacker, pack, unpack, packPiece, unpackPiece, crc16, PIECE, RING };
