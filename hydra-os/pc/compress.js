#!/usr/bin/env node
// ****************************************************************************
// compress.js - the Hydra's compress on the PC: stdin to stdout, packed, or with -d unpacked; or files, named.  What it
// makes the Hydra's compress -d unpacks, and a file opened with O_COMPRESS; what they make, it does
// (docs/design/plans/COMPRESS.md; ../../base/tools/pack.js).
//
// Usage: node compress.js [-d] [IN [OUT]]
//   -d    unpack
//   IN    a file, or - (stdin); OUT: a file, or - (stdout)
// Each piece that comes is passed on at once.  Exit status: 0; 1 it couldn't be done, said on stderr; 2 the command
// line's wrong.  In PowerShell name the files: its | and > make text of the bytes.
// ****************************************************************************
'use strict';
const fs = require('fs');
const { packer, unpacker } = require('../../base/tools/pack.js');

const args = process.argv.slice(2), unpacks = args[0] === '-d';
if (unpacks) args.shift();
if (args.length > 2 || args.some(a => /^-./.test(a))) {
  console.error('usage: node compress.js [-d] [IN [OUT]]');
  process.exit(2);
}
const [from = '-', to = '-'] = args;

async function run() {
  const input = from === '-' ? process.stdin : fs.createReadStream(from);
  const codec = unpacks ? unpacker() : packer();
  let output = null;
  const put = async bytes => {
    if (!output) output = to === '-' ? process.stdout : fs.createWriteStream(to);
    if (bytes.length) await new Promise((ok, bad) => { output.once('error', bad); output.write(bytes, e => { output.off('error', bad); e ? bad(e) : ok(); }); });
  };
  for await (const piece of input) {
    await put(codec.write(piece));
    if (codec.over) break;
  }
  const rest = codec.end();
  await put(rest || Buffer.alloc(0));
  if (to !== '-') await new Promise((ok, bad) => output.end(e => (e ? bad(e) : ok())));
}

run().then(() => { if (from === '-') process.stdin.destroy(); }, e => {
  console.error('compress: ' + e.message);
  process.exitCode = 1;
  if (from === '-') process.stdin.destroy();
});
