#!/usr/bin/env node
// joints.js - how much soldering a board is: the pads of each part in a layout file (.kicad_pcb), counted, and
// summed by building step (Chapter 4's steps, as figures.sh colours them).  A through-hole pad is a joint; so is a
// surface-mount pad.  Holes with no copper (mounting holes) aren't counted.
//
// Usage: node manual/tools/joints.js PCB [--steps] [--parts]
//   --steps   the main board's six steps (the default for hydra-16.kicad_pcb)
//   --parts   each part's count too
'use strict';
const fs = require('fs');

// Chapter 4's steps: the parts of each (as figures.sh has them)
const STEPS = [
  ['1 The resistors and resistor networks', 'R1-R31,RN1-RN5'],
  ['2 The ceramic capacitors', 'C1-C16,C23-C50,C52,C57,C58,C60-C64,C66-C71,C73,C74,C76-C78,C81-C94,C96,C98-C101'],
  ['3 The chip sockets', 'U1-U42,U44-U47,IC1,J28'],
  ['4 The oscillators, the crystal, the reset chip, the pin headers and sockets', 'Y1-Y3,U43,J4,J5,J9,J10,J27,J31,J18-J25'],
  ['5 The electrolytic capacitors and the fuses', 'C17-C22,C51,C53-C56,C59,C65,C72,C75,C79,C80,C95,C97,F1-F3'],
  ['6 The connectors, the memory slots and the battery holder', 'J1,J2,J29,J30,J3,J11,J12-J17,J26,BT1'],
];
function expand(spec) {
  const out = new Set();
  for (const p of spec.split(',')) {
    const m = /^([A-Z]+)(\d+)-([A-Z]+)(\d+)$/.exec(p);
    if (m) for (let n = +m[2]; n <= +m[4]; n++) out.add(m[1] + n); else out.add(p);
  }
  return out;
}

// Each footprint's reference and pads, from the file's text: a footprint's block runs to the next one's start
function parts(file) {
  const t = fs.readFileSync(file, 'utf8');
  const out = [];
  const starts = [...t.matchAll(/^\s*\((?:footprint|module) /gm)].map(m => m.index);
  starts.forEach((s, i) => {
    const block = t.slice(s, i + 1 < starts.length ? starts[i + 1] : t.length);
    const ref = (/\(property "Reference" "([^"]+)"/.exec(block) || /\(fp_text reference "?([^"\s)]+)/.exec(block) || [])[1];
    if (!ref || /^H\d+$/.test(ref)) return;                     // (H1 ...: the mounting holes, not soldered)
    const pads = new Set(), kinds = new Set();
    for (const m of block.matchAll(/\(pad "?([^"\s)]*)"? (thru_hole|smd)\b/g)) { pads.add(m[1] + '/' + pads.size * (m[1] === '' ? 1 : 0)); kinds.add(m[2]); }
    if (pads.size) out.push({ ref, pads: pads.size, smd: kinds.has('smd') && !kinds.has('thru_hole') });
  });
  return out;
}

function main() {
  const args = process.argv.slice(2);
  const file = args.find(a => !a.startsWith('--'));
  if (!file) { console.error('usage: joints.js PCB [--steps] [--parts]'); process.exit(2); }
  const ps = parts(file);
  const total = ps.reduce((n, p) => n + p.pads, 0);
  if (args.includes('--parts')) for (const p of ps.slice().sort((a, b) => a.ref.localeCompare(b.ref, 'en', { numeric: true }))) console.log(p.ref.padEnd(6) + String(p.pads).padStart(4) + (p.smd ? '  smd' : ''));
  if (args.includes('--steps') || /hydra-16\.kicad_pcb$/.test(file)) {
    const seen = new Set();
    for (const [name, spec] of STEPS) {
      const refs = expand(spec);
      const mine = ps.filter(p => refs.has(p.ref));
      mine.forEach(p => seen.add(p.ref));
      console.log(String(mine.reduce((n, p) => n + p.pads, 0)).padStart(5) + ' joints, ' + String(mine.length).padStart(3) + ' parts  step ' + name);
    }
    const rest = ps.filter(p => !seen.has(p.ref));
    if (rest.length) console.log(String(rest.reduce((n, p) => n + p.pads, 0)).padStart(5) + ' joints, ' + String(rest.length).padStart(3) + ' parts  in no step: ' + rest.map(p => p.ref).join(' '));
  }
  console.log(String(total).padStart(5) + ' joints, ' + String(ps.length).padStart(3) + ' parts  in all (' + ps.filter(p => p.smd).reduce((n, p) => n + p.pads, 0) + ' surface-mount)');
}
main();
