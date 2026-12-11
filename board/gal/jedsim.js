// Evaluate a GAL22V10 or GAL16V8 (complex mode) JEDEC fuse map at its pins,
// combinational outputs only.  Exports load(file) -> f(pinvals) -> {pin: 0/1/'Z'}.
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
    let pv = { ...inp }, out = {};
    for (let pass = 0; pass < 4; pass++) {
      let row = 1; out = {};
      for (let i = 0; i < 10; i++) {
        const pin = 23 - i, s0 = f[5808 + 2 * i], s1 = f[5809 + 2 * i];
        const oe = rowTrue(row, pv); let sum = false, unknown = false;
        for (let k = 1; k <= nterms[i]; k++) { const r = rowTrue(row + k, pv); if (r === null) unknown = true; else if (r) sum = true; }
        row += 1 + nterms[i];
        if (s1 !== 1) continue;                    // registered: not used here
        if (oe === false) { out[pin] = 'Z'; continue; }
        if (unknown && !sum) continue;
        out[pin] = s0 ? +sum : +!sum;
      }
      pv = { ...Object.fromEntries(Object.entries(out).filter(e => e[1] !== 'Z')), ...inp };
    }
    return out;
  };
}
function g16v8(file) {
  const { f } = fuses(file);
  const colOf = { 2: 0, 1: 2, 3: 4, 18: 6, 4: 8, 17: 10, 5: 12, 16: 14, 6: 16, 15: 18, 7: 20, 14: 22, 8: 24, 13: 26, 9: 28, 11: 30 };
  const colPins = []; for (const [p, c] of Object.entries(colOf)) colPins[c >> 1] = +p;
  if (f[2192] !== 1 || f[2193] !== 1) throw new Error(file + ': not complex mode (SYN ' + f[2192] + ' AC0 ' + f[2193] + ')');
  const rowTrue = (r, pv) => { for (let c = 0; c < 32; c += 2) if (f[r * 32 + c] === 0 && f[r * 32 + c + 1] === 0) return false; for (let c = 0; c < 32; c++) if (f[r * 32 + c] === 0) { const v = pv[colPins[c >> 1]]; if (v === undefined || v === 'Z') return null; if ((c & 1 ? 1 - v : v) === 0) return false; } return true; };
  return function (inp) {
    const out = {};
    for (let i = 0; i < 8; i++) {
      const pin = 19 - i, xor = f[2048 + i];
      const ptd = k => f[2128 + i * 8 + k];
      const oe = ptd(0) ? rowTrue(i * 8, inp) : false;
      let sum = false; for (let k = 1; k < 8; k++) if (ptd(k) && rowTrue(i * 8 + k, inp)) sum = true;
      out[pin] = oe ? (xor ? +sum : +!sum) : 'Z';
    }
    return out;
  };
}
module.exports = { g22v10, g16v8 };
