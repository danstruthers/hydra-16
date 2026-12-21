// Check the GALs against the 1.8D gates they replace (and U26, the 74F139 whose halves decode U9's FFF read
// strobe), and 2.0A's U27 against V2.0's GAL G and the RAM window's strobes, over every input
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
      const p = pins[n]; if (!p) continue;        // (an intermediate, as SPI's ACRW: expanded where it's used)
      const val = ev(terms);
      const oe = eqs[n + '.oe'] ? ev(eqs[n + '.oe']) : true;
      out[p.pin] = oe ? +(p.neg ? !val : val) : 'Z';
    }
    return out;
  };
}

const J = require('./jedsim'), useJed = !process.argv.includes('--doc');
const deca = useJed ? J.g22v10('DECA.jed') : load('deca'), decb = useJed ? J.g22v10('DECB.jed') : load('decb');
const irq = useJed ? J.g22v10('IRQ.jed') : load('irq'), spi = useJed ? J.g22v10('SPI.jed') : load('spi');
const mem = useJed ? J.g22v10('MEM.jed') : load('mem');
console.log(useJed ? 'checking the JEDEC fuse maps' : 'checking the .doc equations');
let bad = 0;
const fail = (what, ctx) => { if (bad++ < 20) console.log('MISMATCH', what, JSON.stringify(ctx)); };

// ---- address decode: every A15-A0, PHI2, RWB, and DDIR's present state Q (U8 pin 16, fed back) ----
const DEC_BITS = [16, 17, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 18];   // x's bits on U8's inputs, pins 1-11, 13-15, 16
for (let x = 0; x < (1 << 19); x++) {
  const A = i => (x >> i) & 1; const PHI2 = (x >> 16) & 1, RWB = (x >> 17) & 1, Q = (x >> 18) & 1;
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
    nIO,
    nBRO: n(u12c & u11d) | nRWB,           // 1.9A: reads only (the banked ROMs' /OE)
    nOSR: PHI1 | u11c | nRWB,              // 1.9A: reads only (the OS ROM's /OE)
    nBRA: n(A(15) & u9y2),                // 1.9A: not gated (1.8D: n(u11d & u9y2), with PHI2)
    DDIR: (PHI2 & nRWB) | (nRWB & Q),     // U11B in 1.8D (PHI2 & nRWB); 1.9A holds it after PHI2 falls, until RWB rises
    IC1RW: (u10a | PHI1) | A(0), IC3RW: (u10a | PHI1) | n(A(0)),
    // 1.9A: the 74F543s' strobes.  A write: 1.8D's latch enable (U17, NOR of the select and RWB) inverted, /LEAB.
    // A read: 1.8D's 541's enables (G1 !RWB, G2 the select), here U26B's outputs, /OEBA.
    nFFF0W: nIOP15 | nIOB(0) | RWB, nFFF1W: nIOP15 | nIOB(1) | RWB, nFFF2W: nIOP15 | nIOB(2) | RWB, nFFF3W: nIOP15 | nIOB(3) | RWB,
    nFFF0R: nIOP15 | nIOB(0) | nRWB, nFFF1R: nIOP15 | nIOB(1) | nRWB, nFFF2R: nIOP15 | nIOB(2) | nRWB, nFFF3R: nIOP15 | nIOB(3) | nRWB,
    // 2.0A: the switch register's read ($FFF4, V2.0's Z register; nothing there in 1.8D)
    nFFF4R: n(PHI2 & RWB & ((x & 0xffff) === 0xfff4 ? 1 : 0)),
    nVEC: nFFFE & nFFFF,                  // nVEC: 1.9A, both of 1.8D's (U46 takes A0)
    nMWE: n(PHI2 & nRWB),   // nMWE: new in 1.9A (was RWB)
    nMOE: n(PHI2 & RWB),                  // nMOE (!RWB_M): new in 1.9A (was !RWB, 1.8D's U61C)
  };
  // 1.9A
  const decPins = y => ({ 1: (y >> 16) & 1, 2: (y >> 17) & 1, 3: (y >> 15) & 1, 4: (y >> 14) & 1, 5: (y >> 13) & 1, 6: (y >> 12) & 1,
    7: (y >> 11) & 1, 8: (y >> 10) & 1, 9: (y >> 9) & 1, 10: (y >> 8) & 1, 11: (y >> 7) & 1, 13: (y >> 6) & 1, 14: (y >> 5) & 1, 15: (y >> 4) & 1, 16: (y >> 18) & 1 });
  const oa = deca(decPins(x));
  // No static hazard on DDIR: when one of U8's inputs changes and DDIR is 1 before and after, one product term is true
  // throughout (PHI2 falling in a write: !RWB AND DDIR).  A3-A0 are not U8's inputs: their first value only.
  if (useJed && (x & 15) === 0) {
    if (oa.pol[16] !== 1) fail('DDIR polarity', {});
    if (oa[16] === 1) for (const b of DEC_BITS) {
      const o2 = deca(decPins(x ^ (1 << b)));
      if (o2[16] === 1 && !oa.terms[16].some(t => o2.terms[16].includes(t))) fail('DDIR hazard', { addr: (x & 0xffff).toString(16), PHI2, RWB, Q, bit: b });
    }
  }
  const ob = decb({ 1: oa[19], 2: oa[20], 3: oa[18], 4: A(3), 5: A(2), 6: A(1), 7: A(0), 8: PHI2, 9: RWB, 10: 0, 11: 0, 13: 0 });
  // 2.0A: U26A (74F139): /G = nFFFR_S (U9 pin 17), A = A2, B = GND: Y0 nTUVW_R, Y1 nFFF4_R (the switch register).
  // U26B: /G = nTUVW_R, A = A0, B = A1, Y0-Y3 the four read strobes
  const u26a = k => (ob[17] ? 1 : (A(2) === k ? 0 : 1));
  const u26b = k => (u26a(0) ? 1 : ((A(1) << 1 | A(0)) === k ? 0 : 1));
  const got = {
    nIO: oa[23], nBRA: oa[22], nBRO: oa[21], nMWE: oa[17], DDIR: oa[16], nOSR: ob[23],
    nFFF0W: ob[22], nFFF1W: ob[21], nFFF2W: ob[20], nFFF3W: ob[19], nVEC: ob[18],
    nFFF0R: u26b(0), nFFF1R: u26b(1), nFFF2R: u26b(2), nFFF3R: u26b(3), nFFF4R: u26a(1),
    IC1RW: ob[16], IC3RW: ob[15], nMOE: ob[14],
  };
  for (const k of Object.keys(ref)) if (ref[k] !== got[k]) fail('decode ' + k, { addr: (x & 0xffff).toString(16), PHI2, RWB, Q, ref: ref[k], got: got[k] });
}
console.log('decode: 524288 cases checked' + (useJed ? ', and DDIR\'s hazards' : ''));

// ---- IRQ: every combination of lines 0-14 (1.8D's line 15 held inactive: it had nothing on it) and DMAB ----
function ls148(I, EI) {   // I[0..7] active low; returns {A:[a0,a1,a2], GS, EO}
  if (EI) return { A: [1, 1, 1], GS: 1, EO: 1 };
  for (let k = 7; k >= 0; k--) if (!I[k]) return { A: [1 - (k & 1), 1 - ((k >> 1) & 1), 1 - ((k >> 2) & 1)], GS: 0, EO: 1 };
  return { A: [1, 1, 1], GS: 1, EO: 0 };
}
for (let x = 0; x < (1 << 16); x++) {
  const nIRQ = i => (i === 15 ? 1 : (x >> i) & 1), DMAB = (x >> 15) & 1;
  const u17 = ls148([7, 6, 5, 4, 3, 2, 1, 0].map(nIRQ), 0);
  const u18 = ls148([15, 14, 13, 12, 11, 10, 9, 8].map(nIRQ), u17.EO);
  const IRQ = 1 - (u18.GS & u17.GS);
  const e = [1 - (u18.A[0] & u17.A[0]), 1 - (u18.A[1] & u17.A[1]), 1 - (u18.A[2] & u17.A[2]), u17.GS];
  const pv = {}; [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 16].forEach((p, i) => pv[p] = nIRQ(i)); pv[17] = DMAB;
  const o = irq(pv);
  if (o[18] !== 1 - IRQ) fail('nIRQ', { lines: x.toString(16), ref: 1 - IRQ, got: o[18] });     // 1.9A: active low (U11B, U45)
  if (o[23] !== 1 - DMAB) fail('DMA', { DMAB, got: o[23] });                                     // 1.8D's U22 section
  if (IRQ) {
    const ge = [o[22], o[21], o[20], o[19]];
    if (ge.join() !== e.join()) fail('E', { lines: x.toString(16), ref: e, got: ge });
    let L = 0; while (nIRQ(L)) L++;               // check the documented rule too
    const want = L ^ 7; if (ge.reduce((s, b, i) => s | (b << i), 0) !== want) fail('L^7', { lines: x.toString(16), L, got: ge });
  }
}
console.log('irq: 65536 cases checked (32768 line patterns, DMAB both ways)');

// ---- SPI ----
// Its inputs by pin, and pin 19 (SR_OUT) fed back: the latch's present state Q.  Against: the VIA's ACR bit 4 as the
// VIA keeps it (written from D4 by a write to $FF0B while PHI2 is high, cleared by RESB), and the 1.9A SPI it selects;
// and RWB, the CPU's P_RWB while DMAB is high, off while it is low (1.8D's U61A, a 74F125 with DMA on its /OE);
// and PHI1, PHI2 inverted (1.8D's U22 section).
const SPI_IN = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 15, 16, 17, 19];
const spiPins = x => Object.fromEntries(SPI_IN.map((p, i) => [p, (x >> i) & 1]));
for (let x = 0; x < (1 << SPI_IN.length); x++) {
  const v = spiPins(x);
  const [PHI2, RWB, nIOP0, D4, RESB, SCLK, CB1, MOSIB, CB2, MISO, Q] = [1, 2, 3, 8, 9, 10, 11, 15, 14, 13, 19].map(p => v[p]);
  const A = v[4] | v[5] << 1 | v[6] << 2 | v[7] << 3;
  const acrw = !nIOP0 && A === 0xB && !RWB && PHI2;
  const ref = { 19: RESB ? (acrw ? D4 : Q) : 0, 23: SCLK & CB1, 22: Q ? CB2 : MOSIB, 21: Q ? 'Z' : MISO, 18: v[16] ? v[17] : 'Z', 20: 1 - PHI2 };
  const o = spi(v);
  for (const k of [19, 23, 22, 21, 18, 20]) if (o[k] !== ref[k]) fail('spi ' + k, { pins: v, ref: ref[k], got: o[k] });
  if (!useJed) continue;
  // No static hazard on SR_OUT or SPI_MOSI: when one input changes and the output is 1 before and after, one product
  // term is true throughout (the latch's D4 AND SR_OUT, MOSI's VIA_MOSI AND CB2)
  for (const pin of [19, 22]) {
    if (o.pol[pin] !== 1) fail('spi ' + pin + ' polarity', {});
    if (o[pin] !== 1) continue;
    for (let b = 0; b < SPI_IN.length; b++) {
      const o2 = spi(spiPins(x ^ (1 << b)));
      if (o2[pin] === 1 && !o.terms[pin].some(t => o2.terms[pin].includes(t))) fail('spi hazard ' + pin, { pins: v, input: SPI_IN[b] });
    }
  }
}
console.log('spi: ' + (1 << SPI_IN.length) + ' cases checked' + (useJed ? ', and their hazards' : ''));
// ---- U27 (2.0A): the BIOS ROM's address and the RAM window's strobes, every PHI2, RWB, A15-A12 and W0-W5 ----
// Against V2.0's GAL G (ROMA12 = A12 # RW0, ROMA13-18 = !A12 & RW1-RW6), six bits of W: $Fxxx is the ROM's $1xxx,
// $Exxx page W; and nWOE, nWWE: a read, a write of $8000-$9FFF while PHI2 is high.  Pins 14 and 15 never driven.
for (let x = 0; x < (1 << 12); x++) {
  const [PHI2, RWB, A15, A14, A13, A12] = [0, 1, 2, 3, 4, 5].map(i => (x >> i) & 1), Wv = x >> 6;
  const o = mem({ 1: PHI2, 2: RWB, 3: A15, 4: A14, 5: A13, 6: A12, 7: Wv & 1, 8: (Wv >> 1) & 1, 9: (Wv >> 2) & 1,
    10: (Wv >> 3) & 1, 11: (Wv >> 4) & 1, 13: (Wv >> 5) & 1, 14: 0, 15: 0 });
  const romPage = A12 ? 1 : Wv;                                   // the ROM's 4K block, its A12-A17
  const win = PHI2 & A15 & (1 - A14) & (1 - A13);
  const ref = { 23: romPage & 1, 22: (romPage >> 1) & 1, 21: (romPage >> 2) & 1, 20: (romPage >> 3) & 1, 19: (romPage >> 4) & 1,
    18: (romPage >> 5) & 1, 17: 1 - (win & RWB), 16: 1 - (win & (1 - RWB)) };
  for (const k of Object.keys(ref)) if (o[k] !== ref[k]) fail('mem ' + k, { PHI2, RWB, A15, A14, A13, A12, W: Wv, ref: ref[k], got: o[k] });
  for (const k of [14, 15]) if (o[k] !== undefined && o[k] !== 'Z') fail('mem ' + k + ' driven', { got: o[k] });
}
console.log('mem: 4096 cases checked');
console.log(bad ? bad + ' MISMATCHES' : 'all match');
