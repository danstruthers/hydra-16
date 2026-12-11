// Check the four GALs against the 1.8D gates they replace, over every input
// combination: the JEDEC fuse maps (what gets programmed), or with --doc the
// equations CUPL wrote to its .doc files (cupl -x).
// usage: node verify.js [--doc]   (in board/gal)
const fs = require('fs');

function load(name) {
  const pld = fs.readFileSync(name + '.pld', 'utf8');
  const doc = fs.readFileSync(name + '.doc', 'utf8');
  const pins = {};             // variable -> {pin, neg}
  for (const m of pld.matchAll(/^\s*PIN\s+(\d+)\s*=\s*(!?)(\w+)\s*;/gm))
    pins[m[3]] = { pin: +m[1], neg: m[2] === '!' };
  const sec = doc.split('Expanded Product Terms')[1].split('Symbol Table')[0];
  const eqs = {};
  for (const m of sec.matchAll(/^(\w+(?:\.oe)?)\s*=>\s*\n([\s\S]*?)(?=\n\s*\n)/gm)) {
    const terms = m[2].replace(/\s+/g, ' ').trim().split('#').map(t => t.trim().split('&').map(l => l.trim()));
    eqs[m[1]] = terms;
  }
  // evaluate: pinvals {pinNumber: 0/1}; returns {pin: 0/1/'Z'} for outputs
  return function (pinvals) {
    const v = {};
    for (const [n, p] of Object.entries(pins)) if (pinvals[p.pin] !== undefined) v[n] = p.neg ? !pinvals[p.pin] : !!pinvals[p.pin];
    const ev = terms => terms.some(t => t.every(l => {
      if (l === '1') return true; if (l === '0') return false;
      const neg = l[0] === '!'; const n = neg ? l.slice(1) : l;
      if (!(n in v)) throw new Error(name + ': no value for ' + n);
      return neg ? !v[n] : v[n];
    }));
    const out = {};
    for (const [n, terms] of Object.entries(eqs)) {
      if (n.endsWith('.oe')) continue;
      const p = pins[n]; const val = ev(terms);
      const oe = eqs[n + '.oe'] ? ev(eqs[n + '.oe']) : true;
      out[p.pin] = oe ? +(p.neg ? !val : val) : 'Z';
    }
    return out;
  };
}

const J = require('./jedsim'), useJed = !process.argv.includes('--doc');
const deca = useJed ? J.g22v10('DECA.jed') : load('deca'), decb = useJed ? J.g22v10('DECB.jed') : load('decb');
const irq = useJed ? J.g22v10('IRQ.jed') : load('irq'), spi = useJed ? J.g16v8('SPI.jed') : load('spi');
console.log(useJed ? 'checking the JEDEC fuse maps' : 'checking the .doc equations');
let bad = 0;
const fail = (what, ctx) => { if (bad++ < 20) console.log('MISMATCH', what, JSON.stringify(ctx)); };

// ---- address decode: every A15-A0, PHI2, RWB ----
for (let x = 0; x < (1 << 18); x++) {
  const A = i => (x >> i) & 1; const PHI2 = (x >> 16) & 1, RWB = (x >> 17) & 1;
  const PHI1 = 1 - PHI2, nRWB = 1 - RWB, n = b => 1 - b;
  // 1.8D
  const nFFxx = n(A(15) & A(14) & A(13) & A(12) & A(11) & A(10) & A(9) & A(8));
  const u8y1 = n(A(7) | A(6) | A(5) | A(4) | A(3)), u8y2 = n(A(13) | A(2) | A(1) | A(15) | A(14));
  const u9y1 = n(A(12) | A(11) | A(10) | A(9) | A(8)), u9y2 = n(A(13) | A(14));
  const u10a = n(nRWB & u8y1 & u8y2 & u9y1), u10b = n(A(15) & A(14) & A(13) & nFFxx);
  const u11d = A(15) & PHI2;
  const u12a = n(A(3)) ^ A(2), u12c = A(14) ^ A(13), u12d = A(2) ^ A(1);
  const nIO = nFFxx | PHI1;
  const a74 = (x >> 4) & 15;
  const nIOP15 = n(n(nIO) & (a74 === 15 ? 1 : 0));
  const en20 = n(nIO) & n(nIOP15) & u12a, a20 = x & 7;
  const nIOB = k => n(en20 & (a20 === k ? 1 : 0));
  const nFFFE = nIOP15 | nIOB(6), nFFFF = nIOP15 | nIOB(7);
  const u15c = n(A(3) & u12d), nOSRV = nIOP15 | u15c;
  const u11c = u10b & nOSRV;
  const ref = {
    nIO, nBRO: n(u12c & u11d), nBRA: n(u11d & u9y2), nOSR: PHI1 | u11c,
    IC1RW: (u10a | PHI1) | A(0), IC3RW: (u10a | PHI1) | n(A(0)),
    nFFF0: nIOP15 | nIOB(0), nFFF1: nIOP15 | nIOB(1), nFFF2: nIOP15 | nIOB(2), nFFF3: nIOP15 | nIOB(3),
    nFFFE, nFFFF, nMWE: n(PHI2 & nRWB),   // nMWE: new in 1.9A (was RWB)
  };
  // 1.9A
  const pa = { 1: PHI2, 2: RWB, 3: A(15), 4: A(14), 5: A(13), 6: A(12), 7: A(11), 8: A(10), 9: A(9), 10: A(8), 11: A(7), 13: A(6), 14: A(5), 15: A(4) };
  const oa = deca(pa);
  const ob = decb({ 1: oa[19], 2: oa[20], 3: oa[18], 4: A(3), 5: A(2), 6: A(1), 7: A(0) });
  const got = {
    nIO: oa[23], nBRA: oa[22], nBRO: oa[21], nMWE: oa[17], nOSR: ob[23],
    nFFF0: ob[22], nFFF1: ob[21], nFFF2: ob[20], nFFF3: ob[19], nFFFE: ob[18], nFFFF: ob[17],
    IC1RW: ob[16], IC3RW: ob[15],
  };
  for (const k of Object.keys(ref)) if (ref[k] !== got[k]) fail('decode ' + k, { addr: (x & 0xffff).toString(16), PHI2, RWB, ref: ref[k], got: got[k] });
}
console.log('decode: 262144 cases checked');

// ---- IRQ: every combination of the 16 lines ----
function ls148(I, EI) {   // I[0..7] active low; returns {A:[a0,a1,a2], GS, EO}
  if (EI) return { A: [1, 1, 1], GS: 1, EO: 1 };
  for (let k = 7; k >= 0; k--) if (!I[k]) return { A: [1 - (k & 1), 1 - ((k >> 1) & 1), 1 - ((k >> 2) & 1)], GS: 0, EO: 1 };
  return { A: [1, 1, 1], GS: 1, EO: 0 };
}
for (let x = 0; x < (1 << 16); x++) {
  const nIRQ = i => (x >> i) & 1;
  const u17 = ls148([7, 6, 5, 4, 3, 2, 1, 0].map(nIRQ), 0);
  const u18 = ls148([15, 14, 13, 12, 11, 10, 9, 8].map(nIRQ), u17.EO);
  const IRQ = 1 - (u18.GS & u17.GS);
  const e = [1 - (u18.A[0] & u17.A[0]), 1 - (u18.A[1] & u17.A[1]), 1 - (u18.A[2] & u17.A[2]), u17.GS];
  const pv = {}; [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 16, 17].forEach((p, i) => pv[p] = nIRQ(i));
  const o = irq(pv);
  if (o[18] !== IRQ) fail('IRQ', { lines: x.toString(16), ref: IRQ, got: o[18] });
  if (IRQ) {
    const ge = [o[22], o[21], o[20], o[19]];
    if (ge.join() !== e.join()) fail('E', { lines: x.toString(16), ref: e, got: ge });
    let L = 0; while ((x >> L) & 1) L++;          // check the documented rule too
    const want = L ^ 7; if (ge.reduce((s, b, i) => s | (b << i), 0) !== want) fail('L^7', { lines: x.toString(16), L, got: ge });
  }
}
console.log('irq: 65536 cases checked');

// ---- SPI ----
for (let x = 0; x < 64; x++) {
  const [SCLK, CB1, DIR, MOSIB, MISO, CB2] = [0, 1, 2, 3, 4, 5].map(i => (x >> i) & 1);
  const ref = { 19: SCLK & CB1, 18: DIR ? MOSIB : CB2, 17: DIR ? MISO : 'Z' };
  const o = spi({ 1: SCLK, 2: CB1, 3: DIR, 4: MOSIB, 5: MISO, 6: CB2 });
  for (const k of [19, 18, 17]) if (o[k] !== ref[k]) fail('spi ' + k, { x, ref: ref[k], got: o[k] });
}
console.log('spi: 64 cases checked');
console.log(bad ? bad + ' MISMATCHES' : 'all match');
