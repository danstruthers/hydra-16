#!/usr/bin/env node
// ****************************************************************************
// sdcard.js - HydraOS's SD card image (bin/sdcard.img): the files sdcard/sdcard.txt lists (the samples, the sample
// songs: romfs.js's manifest format) and the games' (addon.js), on a HydraFS of SIZE_MB megabytes in a partition (a partition table in block 0,
// the volume from block 2048, as ../base/tools/hydrafs.js's mkfs -p 0 makes it), so a PC sees a card it knows and leaves
// alone.  Stamped at STAMP, so each build makes the same image, byte for byte; every file read back as its source.
// The build (build.js) makes it after the samples; the tests that run a sample have it as their card (SD device 0:
// /sd/0); ../base/tools/sdwrite.js writes it to a card on the PC.
//
// A class's card (EDITIONS: bin/sdcard-hybasic.img, sdcard-hylang.img, sdcard-hyforth.img) is the same without the games, and with a /lib/shell of its own, which
// names the language its books teach: the Hydra then starts in it (the ROM's /lib/shell is after the card's).
//
// Usage: node tools/sdcard.js [--class EDITION] [OUT]        (after a build: OUT, default bin/sdcard.img, or the class's)
// From Node: build(root, out, edition) gives { files, bytes, written } (written: false if the image was already that)
'use strict';
const fs = require('fs');
const path = require('path');
const os = require('os');
const hydrafs = require('../../base/tools/hydrafs.js');
const addons = require('./addon.js');

const SIZE_MB = 16;                                          // The volume (the image is 1M more: the partition's start)
const LABEL = 'HYDRA-16';
const STAMP = (Date.UTC(2026, 0, 1) - Date.UTC(2000, 0, 1)) / 1000;   // 2026-01-01 00:00:00, in seconds since 2000 (the Hydra's)

// The classes' cards: each one's language, its /lib/shell, and a line that prints 3 in it (web.js's check types it);
// the images' and the pages' names
const EDITIONS = {
  hybasic: { language: 'HyBASIC', shell: '/bin/basic -l', three: 'PRINT 1 + 2' },
  hylang: { language: 'hylang', shell: '/bin/hylang -l', three: '(+ 1 2)' },
  hyforth: { language: 'HyForth', shell: '/bin/forth -l', three: '1 2 + .' },
};
const cardFile = edition => (edition ? 'sdcard-' + edition : 'sdcard') + '.img';
const pageFile = edition => (edition ? 'hydra-16-' + edition : 'hydra-16') + '.html';

function build(root, out, edition) {
  if (edition && !EDITIONS[edition]) throw new Error('sdcard: no class ' + edition + ' (' + Object.keys(EDITIONS).join(', ') + ')');
  out = out || path.join(root, 'bin', cardFile(edition));
  const files = edition ? addons.ownCard(root) : addons.card(root);
  if (edition) files.push({ path: 'lib/shell', data: Buffer.from(EDITIONS[edition].shell + '\n', 'latin1') });
  const tmp = path.join(os.tmpdir(), 'hydraos-sdcard-' + process.pid + '.img');
  try {
    hydrafs.setNow(STAMP);
    hydrafs.mkfs(tmp, SIZE_MB, LABEL, undefined, false, 0);
    const v = new hydrafs.Volume(tmp);
    for (const f of [...files].sort((a, b) => (a.path < b.path ? -1 : 1))) {
      const dir = f.path.split('/').slice(0, -1).join('/');
      if (dir) v.mkdir(dir);
      v.put(f.path, f.data);
    }
    v.close();
    const check = new hydrafs.Volume(tmp);                    // Each file read back
    for (const f of files) {
      const e = check.tryWalk(f.path), back = e && !e.isDir ? check.read(e) : null;
      if (!back || !Buffer.from(back).equals(f.data)) throw new Error('sdcard: ' + f.path + ' read back differs');
    }
    check.close();
    const img = fs.readFileSync(tmp);
    const { retry } = require('../../base/tools/images.js');   // (The image held a moment, by a reader or a scanner: again)
    const same = fs.existsSync(out) && retry(() => fs.readFileSync(out)).equals(img);
    if (!same) { fs.mkdirSync(path.dirname(out), { recursive: true }); retry(() => fs.writeFileSync(out, img)); }
    return { files, bytes: files.reduce((n, f) => n + f.data.length, 0), size: img.length, written: !same };
  } finally {
    hydrafs.setNow(null);
    fs.rmSync(tmp, { force: true });
  }
}

if (require.main === module) {
  try {
    const a = process.argv.slice(2), edition = a[0] === '--class' ? a.splice(0, 2)[1] || '?' : undefined;
    const root = path.join(__dirname, '..'), r = build(root, a[0] && path.resolve(a[0]), edition);
    console.log('sdcard: ' + r.files.length + ' files, ' + r.bytes + ' bytes; ' + (r.size / 1048576) + ' MB image' + (r.written ? '' : ' (unchanged)'));
  } catch (e) { console.error(e.message); process.exit(1); }
}
module.exports = { build, SIZE_MB, LABEL, STAMP, EDITIONS, cardFile, pageFile };
