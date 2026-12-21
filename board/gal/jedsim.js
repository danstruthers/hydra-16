// Evaluate a GAL22V10 JEDEC fuse map at its pins.
// Exports g22v10(file) -> f(pinvals) -> {pin: 0/1/'Z'}, combinational outputs only, and g22v10seq(file) for a
// part with registers (below).
const fs = require('fs');
function fuses(file) {
  const t = fs.readFileSync(file, 'latin1');
  const n = +(t.match(/\*QF(\d+)/) || [])[1];
  const f = new Uint8Array(n).fill(0);
  const dflt = t.match(/\*F([01])/); if (dflt) f.fill(+dflt[1]);
  for (const m of t.matchAll(/\*?\s*L(\d+)\s+([01\s]+)/g)) {
    const bits = m[2].replace(/\s/g, ''); for (let i = 0; i < bits.length; i++) f[+m[1] + i] = +bits[i];
  }
  return { f, n };
}
function g22v10(file) {
  const { f } = fuses(file);
  const colPins = [1, 23, 2, 22, 3, 21, 4, 20, 5, 19, 6, 18, 7, 17, 8, 16, 9, 15, 10, 14, 11, 13];
  const nterms = [8, 10, 12, 14, 16, 16, 14, 12, 10, 8];
  const rowTrue = (r, pv) => { for (let c = 0; c < 44; c += 2) if (f[r * 44 + c] === 0 && f[r * 44 + c + 1] === 0) return false; for (let c = 0; c < 44; c++) if (f[r * 44 + c] === 0) { const v = pv[colPins[c >> 1]]; if (v === undefined || v === 'Z') return null; if ((c & 1 ? 1 - v : v) === 0) return false; } return true; };
  return function (inp) {
    // outputs feed back from their pins: iterate to a fixed point (no loops expected)
    // (an input given for an output's pin is what feeds back: a latch's present state)
    let pv = { ...inp }, out = {}, terms = {}, pol = {};
    for (let pass = 0; pass < 4; pass++) {
      let row = 1; out = {}; terms = {};
      for (let i = 0; i < 10; i++) {
        const pin = 23 - i, s0 = f[5808 + 2 * i], s1 = f[5809 + 2 * i];
        const oe = rowTrue(row, pv); let sum = false, unknown = false; const tt = [];
        for (let k = 1; k <= nterms[i]; k++) { const r = rowTrue(row + k, pv); if (r === null) unknown = true; else if (r) { sum = true; tt.push(k); } }
        row += 1 + nterms[i];
        if (s1 !== 1) continue;                    // registered: not used here
        if (oe === false) { out[pin] = 'Z'; continue; }
        if (unknown && !sum) continue;
        out[pin] = s0 ? +sum : +!sum; terms[pin] = tt; pol[pin] = s0;
      }
      pv = { ...Object.fromEntries(Object.entries(out).filter(e => e[1] !== 'Z')), ...inp };
    }
    // the product terms true, by pin, and each output's polarity (1: high when a term is true): for the hazard checks
    Object.defineProperty(out, 'terms', { value: terms }); Object.defineProperty(out, 'pol', { value: pol });
    return out;
  };
}
// Registered parts (2.0A's U29): g22v10seq(file) -> { regs, pins(q, inp), clock(q, inp) }.
// q: {pin: 0/1}, each registered macrocell's flip-flop Q.  The array sees a registered macrocell's /Q (its feedback,
// whatever the pin's polarity); its pin shows Q when active high (S0 = 1), /Q when active low.  A combinational
// macrocell feeds back from its pin.  AR (row 0) clears every Q at once; SP (row 131) sets them all at the clock.
// pins() gives every output pin's level (or 'Z'); clock() gives the Q's after Y1's next rising edge.
function g22v10seq(file) {
  const { f } = fuses(file);
  const colPins = [1, 23, 2, 22, 3, 21, 4, 20, 5, 19, 6, 18, 7, 17, 8, 16, 9, 15, 10, 14, 11, 13];
  const nterms = [8, 10, 12, 14, 16, 16, 14, 12, 10, 8];
  const rowTrue = (r, pv) => {
    for (let c = 0; c < 44; c += 2) if (f[r * 44 + c] === 0 && f[r * 44 + c + 1] === 0) return false;
    for (let c = 0; c < 44; c++) if (f[r * 44 + c] === 0) {
      const v = pv[colPins[c >> 1]]; if (v === undefined || v === 'Z') throw new Error('pin ' + colPins[c >> 1] + ' has no value');
      if ((c & 1 ? 1 - v : v) === 0) return false;
    }
    return true;
  };
  const cells = []; let row = 1;
  for (let i = 0; i < 10; i++) {
    cells.push({ pin: 23 - i, s0: f[5808 + 2 * i], s1: f[5809 + 2 * i], oe: row, first: row + 1, n: nterms[i] });
    row += 1 + nterms[i];
  }
  const sum = (c, pv) => { for (let k = 0; k < c.n; k++) if (rowTrue(c.first + k, pv)) return 1; return 0; };
  const regs = cells.filter(c => c.s1 === 0).map(c => c.pin);
  function array(q, inp) {                    // the array's inputs, with the combinational outputs settled
    const pv = { ...inp };
    for (const c of cells) if (c.s1 === 0) pv[c.pin] = 1 - q[c.pin];
    for (let pass = 0; pass < 4; pass++)
      for (const c of cells) if (c.s1 === 1) {
        if (!rowTrue(c.oe, pv)) { if (inp[c.pin] !== undefined) pv[c.pin] = inp[c.pin]; else delete pv[c.pin]; continue; }
        const s = sum(c, pv); pv[c.pin] = c.s0 ? s : 1 - s;
      }
    return pv;
  }
  return {
    regs,
    pins(q, inp) {
      const pv = array(q, inp), out = {};
      for (const c of cells) {
        if (!rowTrue(c.oe, pv)) { out[c.pin] = 'Z'; continue; }
        out[c.pin] = c.s1 === 0 ? (c.s0 ? q[c.pin] : 1 - q[c.pin]) : pv[c.pin];
      }
      return out;
    },
    clock(q, inp) {
      const pv = array(q, inp), n = {};
      const ar = rowTrue(0, pv), sp = rowTrue(131, pv);
      for (const c of cells) if (c.s1 === 0) n[c.pin] = ar ? 0 : sp ? 1 : sum(c, pv);
      return n;
    },
  };
}
module.exports = { g22v10, g22v10seq };
