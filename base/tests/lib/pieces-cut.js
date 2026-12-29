// ****************************************************************************
// pieces-cut.js - compressed files and the power cut (modules/storage/hfs/packed.s): a card notes each block written to it, and is
// looked at as it was after each: the file system is sound, but for clusters lost; every piece of every compressed file unpacks; and
// nothing was written over a piece while its file still had it, so what a file had is there till what's new is
'use strict';
const fs = require('fs');
const hydrafs = require('../../tools/hydrafs.js');
const BLOCK = 512, SOME = 8;

// card (cards.js: imageCard), its writes noted from now on
function noted(card) {
  const write = card.write;
  card.first = fs.readFileSync(card.file);
  card.log = [];
  card.write = (n, b) => { b = Buffer.from(b); card.log.push({ n, b }); write(n, b); };
  return card;
}

// What's wrong with it after any of its writes.  notes: what there was to see
function everyWrite(card, notes) {
  const disk = Buffer.concat([card.first], card.blocks * BLOCK), at = n => disk.subarray(n * BLOCK, (n + 1) * BLOCK);
  const f = [], good = new Map(), users = new Map();             // (Pieces known to unpack, and their blocks)
  let owner = new Map(), looks = 0, lost = 0, moved = 0;
  // The card as it is, looked at.  owner = each block of a piece, whose it is.  OUT: the blocks that say what's where: the
  // others are files' bytes, or nobody's
  const look = what => {
    const v = new hydrafs.Volume({ read: at, write() { throw new Error('it\'s only looked at'); } }, { readOnly: true }), now = new Map(), meta = new Set();
    const blocksOf = e => v.extents(e).flatMap(x => Array.from({ length: x.len * v.cblocks }, (_, i) => x.start === hydrafs.HOLE ? -1 : v.clusterBlock(x.start) + i));
    let last, raw;
    v.readPiece = (e, n) => {
      const { block, form } = v.piece(e, n), l = [], left = Math.min(4096, e.size - n * 4096);
      if (last !== e) { last = e; raw = blocksOf(e); }
      for (let b = block; b < block + (form & 15); b++) { l.push(raw[b]); now.set(raw[b], e.name + ' piece ' + n); }
      const key = l.join() + ':' + form + ':' + left;
      if (good.has(key)) return;
      hydrafs.Volume.prototype.readPiece.call(v, e, n);
      good.set(key, l);
      for (const b of l) users.set(b, (users.get(b) || new Set()).add(key));
      moved++;
    };
    looks++;
    const all = v.check(), bad = all.filter(p => !/\(lost\)|the superblock says/.test(p));
    if (all.length > bad.length) lost++;
    if (v.version !== 3 && now.size) bad.push('a compressed file on a card of version ' + v.version);
    if (bad.length) f.push(what + ': ' + bad.slice(0, 2).join('; '));
    owner = now;
    for (let b = 0; b < v.dataStart; b++) meta.add(b);
    const visit = e => {
      for (const b of v.extentBlocks(e)) meta.add(b);
      if (e.isDir || e.form & 0x40) blocksOf(e).forEach((b, i) => { if (e.isDir || i % 128 === 0) meta.add(b); });
      if (e.isDir) for (const x of v.entries(e)) if (!x.free) visit(x);
    };
    visit(v.root);
    return meta;
  };
  let meta = look('as it was');
  for (let k = 0; k < card.log.length && f.length < SOME; k++) {
    const { n, b } = card.log[k], what = 'block ' + (k + 1) + ' of ' + card.log.length + ' (' + n + ')';
    if (at(n).equals(b)) continue;
    if (owner.has(n)) f.push(what + ' is written over ' + owner.get(n));
    at(n).set(b);
    for (const key of users.get(n) || []) good.delete(key);
    users.delete(n);
    if (meta.has(n)) meta = look(what);
  }
  notes.push(card.log.length + ' blocks written, ' + looks + ' looks, ' + moved + ' pieces unpacked; clusters lost after ' + lost);
  return f;
}

module.exports = { noted, everyWrite };
