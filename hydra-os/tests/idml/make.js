#!/usr/bin/env node
// ****************************************************************************
// make.js - what danlang makes of the tests' documents (danlang's libraries are the specification of idml/*.inc):
//   node make.js DANLANG              cases.js's (its idml-read) into expect.txt, and looks-cases.js's (its looks.dl) into
//                                     looks-expect.txt, and layout-cases.js's (its layout.dl) into layout-expect.txt.  DANLANG: a tree of it with lib/idml.dl, built (its newest build's run: ../ref/danlang.js)
//   node make.js DANLANG --random idml|looks|layout SEED N DIR   N random documents into DIR (c000 ...), and what they are
//                                     (DIR/expect.txt)
'use strict';
const fs = require('fs'), os = require('os'), path = require('path');
const { execFileSync } = require('child_process');
const { newest } = require('../ref/danlang.js');
const kinds = { idml: '', looks: 'looks-', layout: 'layout-' };
const [, , danlang, opt, kind, seed, n, out] = process.argv;
if (!danlang || (opt && (!out || !(kind in kinds)))) { console.error('usage: node make.js DANLANG [--random idml|looks|layout SEED N DIR]'); process.exit(2); }

const exe = newest(danlang);

function make(k, docs, dir, expect) {
  fs.mkdirSync(dir, { recursive: true });
  docs.forEach((d, i) => fs.writeFileSync(path.join(dir, 'c' + String(i).padStart(3, '0')), d, 'latin1'));
  execFileSync(exe, [path.join(__dirname, kinds[k] + 'dump.dl'), path.join(dir, 'c'), String(docs.length), expect],
    { cwd: danlang, stdio: 'inherit' });
  console.log(docs.length + ' documents: ' + expect);
}
const from = k => require('./' + kinds[k] + 'cases.js');
if (opt) make(kind, from(kind).random(+seed, +n), path.resolve(out), path.join(path.resolve(out), 'expect.txt'));
else for (const k of Object.keys(kinds)) {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'idml-'));
  const out = path.join(__dirname, kinds[k] + 'expect.txt'), { cases, short } = from(k);
  make(k, cases, dir, out);
  if (short) fs.writeFileSync(out, short(fs.readFileSync(out, 'latin1')), 'latin1');
  fs.rmSync(dir, { recursive: true });
}
