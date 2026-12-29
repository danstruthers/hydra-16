#!/usr/bin/env node
// ****************************************************************************
// budget.js - what the build used, and what's left (docs/design/reimplementation-from-scratch.md, §16): the BIOS ROM's
// pages (kernel/bios.cfg), each module's ROM and RAM, and each test RAM program's RAM.  The
// time budgets (IRQ latency, SCALL, kcopy, load times) are measured by the tests: sim/test.js.
//
// Usage: node tools/budget.js          (after a build)
// From Node: report(root, { modules, tests, progs, programs, samples, games, entries }) gives { text, free, ... }.
'use strict';
const fs = require('fs');
const path = require('path');
const { PAGE_ROOM } = require('./biosimg.js');

const hx = (v, n = 4) => '$' + v.toString(16).toUpperCase().padStart(n, '0');

// The map's segment list: { NAME: { start, end, size } }
function segments(map) {
  const out = {}, text = fs.readFileSync(map, 'latin1');
  const list = text.slice(text.indexOf('Segment list:'));
  for (const m of list.matchAll(/^(\w+)\s+([0-9A-F]{6})\s+([0-9A-F]{6})\s+([0-9A-F]{6})/gm))
    out[m[1]] = { start: parseInt(m[2], 16), end: parseInt(m[3], 16), size: parseInt(m[4], 16) };
  return out;
}

function report(root, built = {}) {
  const lines = [], seg = segments(path.join(root, 'obj', 'kernel', 'bios.map'));
  const size = (...names) => names.reduce((n, s) => n + (seg[s] ? seg[s].size : 0), 0);
  const free = [];
  const line = (p, what, used, room, more = '') => {
    free[p] = room - used;
    lines.push('  ' + (p + ' (' + what + '):').padEnd(46) + String(used).padStart(5) + ' bytes, ' + (room - used) + ' free' + more);
  };
  lines.push('BIOS ROM pages (4K):');
  line(0, 'fixed: scheduler, calls, interrupts', size('RESET', 'KFIX', 'KFIXDATA', 'JUMPTABLE', 'KFIX2', 'IDS', 'COMMON', 'SUMFIX'), 0xF00,
    ' (jump table ' + size('JUMPTABLE') / 3 + ' slots)');
  line(1, 'resident: the core, the boot', size('KCODE', 'KRODATA'), PAGE_ROOM);
  for (const [p, what] of [[2, 'tasks, semaphores'], [3, 'task information, memory, the clock'], [4, 'files'], [5, 'environments, SPAWN and the loader'],
    [6, 'namespaces'], [7, 'POST, the debugger'], [8, 'bank programs: RUN, the code cache'], [9, 'bank programs: the loader'],
    [10, 'compressed streams']])
    line(p, what, size('KCODE_P' + p, 'KRODATA_P' + p), PAGE_ROOM);
  const mods = (title, set, dir) => {
    const names = Object.keys(set || {}).sort();
    if (!names.length) return;
    lines.push(title);
    for (const n of names) {
      const d = set[n], top = d.readUInt16LE(22), data = d.readUInt16LE(16), bss = d.readUInt16LE(20), banks = d[33];
      const used = [];                                        // (Each bank but a module's last is filled out with
      for (let b = 0; b < banks; b++) {                       //   $FF: what's used, about)
        let end = Math.min(d.length, (b + 1) * 0x4000);
        if (b < banks - 1) while (end > b * 0x4000 && d[end - 1] === 0xFF) end--;
        used.push(end - b * 0x4000);
      }
      const pc = n => Math.round(n * 100 / 0x4000) + '%';
      const rom = banks > 1 ? String(used[0]).padStart(6) + ' + ' + used.slice(1).join(' + ') + ' bytes ROM (' + ['', '', 'two', 'three', 'four', 'five', 'six', 'seven', 'eight'][banks] +
        ' banks: ' + used.slice(0, -1).map(pc).join(', ') + ' and ' + pc(used[banks - 1]) + ')' :
        String(d.length).padStart(6) + ' bytes ROM (' + pc(d.length) + ' of a bank)';
      lines.push('  ' + n.padEnd(12) + rom +
        (top > 0x0400 ? '   RAM ' + hx(0x0400) + '-' + hx(top - 1) + ' (data ' + data + ', BSS ' + bss + ')' : '   no RAM'));
    }
  };
  mods('Modules:', built.modules);
  mods('Test modules:', built.tests);
  const rams = (title, set) => {
    const names = Object.keys(set || {}).sort();
    if (names.length) lines.push(title);
    for (const n of names) {
      const d = set[n], load = d.readUInt16LE(8), top = d.readUInt16LE(22), bss = d.readUInt16LE(20);
      if (d[6] & 0x04) {                                        // (A bank program: its o65 module's sizes)
        const o = 48, w = i => d.readUInt16LE(o + i), task = d[6] & 0x08 ? ', a task of its own' : '';
        lines.push('  ' + n.padEnd(12) + String(d.length).padStart(6) + ' bytes   bank program: ' + (w(10) + w(14)) + ' of image, BSS ' + w(18) + ', zero page ' + w(22) + task);
        continue;
      }
      lines.push('  ' + n.padEnd(12) + String(d.length).padStart(6) + ' bytes   RAM ' + hx(load) + '-' + hx(top - 1) + ' (BSS ' + bss + ')');
    }
  };
  rams('The ROM disk\'s programs (/rom/bin):', built.programs);
  rams('The SDK\'s samples (/rom/sample):', built.samples);
  rams('The games (on the SD card):', built.games);
  rams('Test RAM programs:', built.progs);
  if (free[0] < 128 || free[1] < 128) lines.push('WARNING: under 128 bytes left on BIOS ROM page 0 or 1');
  return { text: lines.join('\n'), free, segments: seg };
}

if (require.main === module) console.log(report(path.join(__dirname, '..')).text);
module.exports = { report, segments };
