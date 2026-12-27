// make.js - (dq0d) the denizens' data files, after its build (build.js calls build): kinds.txt (the game's bestiary)
// made obj/games/dq0d.dat, 40 bytes a kind (dq0d.c's struct dkind), the first none (its flags the kinds' count, the
// first too, its styles the factions'; a kind's styles' high bits its way with a foe it's brought down); then
// factions.txt's factions, 32 bytes each (struct faction), the first none; then each kind's belongings' ways, 11 bytes
// a kind, the first none (dq0d.c's struct dkx: its keeps, its standing, its home's three room uses, 2026-10-27; its
// body; its rank, 2026-10-30; its way with water; its day and its work's room; its pastimes, 2026-10-31).
// And the kinds' traces (slice 4.1: their tread, marks, smell, scent and nose) made obj/games/dq0tr.dat, 64 bytes a
// kind (the world's traces' store, dq0w/wtrace.c's struct tkind), the first the character's own.  And each world's lore
// (lore.h; ../dq0/WORLDS.md: ../dq0/worlds/NAME): its peoples.txt made obj/games/worlds/NAME/peoples.dat, its
// deities.txt deities.dat, 64 bytes a record (struct people, struct deity), the first none (its first byte the records'
// count), their words after; and its deities' names, spaces between, gods.txt (the UI's, as a game in that world begins:
// the commands' words), the default world's obj/games/dq0g.txt too (for dq0w's make: in the kinds' bank, the UI's, so a
// game in the default world opens no file of them).
'use strict';
const fs = require('fs');
const path = require('path');
const H = require('../dq0/tools/dq0build.js').hub(), C = H.C;   // (The headers' numbers, the build's: ../dq0/hubgen.js)

const WAYS = { s: 0x01, l: 0x02, w: 0x04, a: 0x08, f: 0x20, t: 0x40 };   // dq0d.c's K_SHY, K_LAIR, K_WAYS, K_BOLD, K_LIGHTS, K_SWEEPS
const K_BONES = 0x10, K_NOSE = 0x80;            //   and K_BONES, K_NOSE (a hunter by smell: its nose 6 or more)
const HELP = { k: 0x10, r: 0x20, d: 0x40, m: 0x80 };   // Its way with a foe it's brought down (dq0d.c's H_KILLS,
                                                //   H_ROBS: in its styles' byte's high bits, the flags full); and its
                                                //   digging (slice 4.11's: dq0d.c's K_DIGS a burrower's claws, K_MINES
                                                //   a miner's tools)
const TREC = 64, NOSE_HUNTS = 6;                // (wtrace.c's struct tkind: a kind's traces)
const STYLES = { b: C.ST_BUILT, n: C.ST_NATURAL, m: C.ST_MINE, x: C.ST_MIXED };   // level.h's ST_*: a bit each
const MINDS = { m: 0, b: 1, l: 2, a: 3, c: 4 }; // dq0d.c's M_*
const AT = { h: C.AT_HOSTILE, u: C.AT_UNFRIENDLY, w: C.AT_WARY, i: C.AT_INDIFFERENT, f: C.AT_FRIENDLY };   // hub.h's AT_*
const KREC = 40, FREC = 32, NFACT = 8, NFILE = 16;   // (dq0d.c's: a kind's record, a faction's, a game's factions at
                                                //   most; the file's: the history's past a stand-in's, 2026-10-29)
const XREC = 11, DAYS = '-dncw', PASTIMES = 'rdgtskmw', BODIES = ['two', 'four', 'serpent', 'many', 'wings', 'none'], KEEPS = 'bohclH', USES = 'chlvygaskpbreqowitdf';   // (dq0d.c's struct dkx; its KP_*; world.h's U_*)
const RANKS = { '-': 0, c: 1, l: 2, s: 2 };     // (dq0d.c's RK_*: a kind's rank in its faction, HOUSE.md's morale; a spiritual
                                                //   leader as a lord)
const { SND_KINDS } = C;                        // (hub.h's: the kinds at most, the first none; the themes' bits)
const LANDS = 'mhfscp', CLIMATES = 'ctw';       // lore.h's LA_*, CL_*: a bit each, in order
const LIGHTS = { '*': 0, d: 1, l: 2 }, NATURES = { a: 0, v: 1, m: 2, f: 3, d: 4 };  // LI_*, NA_*
const ARMS = ['bite', 'claws', 'sting', 'crush', 'horns', 'talons', 'touch', 'weapon'];  // AR_*: a bit each
const PURPOSES = H.words('SP_HALLS');           // theme.h's SP_*
const DOMAINS = ['war', 'fire', 'cruelty', 'death', 'undead', 'chaos', 'wealth', 'pleasure', 'bargains', 'beasts',
  'change', 'serpents', 'honour', 'battle', 'protection', 'shadow', 'deceit', 'nightmares', 'thieves', 'healing',
  'harvest', 'mercy', 'courage', 'storms', 'cold', 'knowledge', 'puzzles', 'law', 'dreams', 'magic', 'stars',
  'stone'];                                     // lore.h's DO_*
const GOOD = ['good', 'neutral', 'evil'], ORDER = ['order', 'balance', 'chaos'];   // TE_*
const BURIALS = ['none', 'crypt', 'barrow', 'pyre', 'earth'];                       // BU_*
const LREC = 64;                                // (lore.h's struct people, struct deity)
const { SQ_FT } = C;                            // rs.h's: a square's feet (kinds.txt's distances in feet)

const { rows, blocks } = require('../dq0/tools/dq0build.js');   // (A file's rows, its blocks: the make.js files' readers)
const lines = f => rows(f, 'utf8');
const WORLD = require('../dq0/worlds/worlds.js');

// A file of keys and values (peoples.txt, deities.txt): its lines, each its key and its values (a line begun with a
// space goes on with the last: its last value, or with a bar first, more values), in blocks each begun by first

// Letters' bits: each letter's place in set ('*': all)
const bits = (s, set, what) => s === '*' ? (1 << set.length) - 1 : [...s].reduce((a, c) => {
  if (set.indexOf(c) < 0) throw new Error(`dq0d: ${what}: ${s}`);
  return a | 1 << set.indexOf(c);
}, 0);

// The words after the records: each 0-ended, its offset from the file's start (0: none)
function words(base) {
  const parts = [];
  let at = base;
  return {
    add(s) {
      if (!s || s === '-') return 0;
      const b = Buffer.from(s + '\0', 'latin1'), o = at;
      parts.push(b);
      at += b.length;
      if (at > 0xFFFF) throw new Error('dq0d: the lore\'s words past 64K');
      return o;
    },
    list(v) {                                   // (Several, one after another, each 0-ended)
      const o = at;
      v.forEach(s => { const b = Buffer.from(s + '\0', 'latin1'); parts.push(b); at += b.length; });
      return o;
    },
    get data() { return Buffer.concat(parts); }
  };
}

function build({ dir, objdir, say = () => {} }) {
  require('../dq0/tools/dq0build.js').pack(objdir, 'dq0d');   // (Its overlays' file packed: obj/games/dq0d.ovp)
  const facs = lines(path.join(dir, 'factions.txt')), names = facs.map(f => f[0]);
  const kinds = lines(path.join(dir, 'kinds.txt')), keys = kinds.map(f => f[1]);
  if (facs.length >= NFILE) throw new Error('dq0d/factions.txt: more than ' + (NFILE - 1) + ' factions');
  if (kinds.length >= SND_KINDS) throw new Error('dq0d/kinds.txt: more than ' + (SND_KINDS - 1) + ' kinds');
  const out = Buffer.alloc(KREC * (kinds.length + 1) + FREC * (facs.length + 1) + (XREC + 1) * (kinds.length + 1));   // (And a
                                                //   byte a kind after the dkx records: its prey, one19b's)
  out[20] = kinds.length + 1;
  out[21] = facs.length + 1;
  kinds.forEach((f, i) => {
    const at = KREC * (i + 1), pair = s => s.split('-').map(Number), fac = names.indexOf(f[11]) + 1;
    const bad = () => { throw new Error(`dq0d/kinds.txt: line ${i + 1}: ${f.join(' | ')}`); };
    if (f.length !== 37 || !/^(-|[1-6]-[1-6]f?)$/.test(f[36]) || !(f[35] === '-' || [...f[35]].every(c => PASTIMES.includes(c))) || DAYS.indexOf(f[33]) < 0 || !(f[34] === '-' || f[34].length === 1 && USES.includes(f[34])) || !/^([0-9]s?|f)$/.test(f[32]) || !(f[31] in RANKS) || BODIES.indexOf(f[30]) < 0 || KEEPS.indexOf(f[27]) < 0 || !/^[0-4]$/.test(f[29]) || !(f[28] === '*' || /^[a-z]{1,3}$/.test(f[28]) && [...f[28]].every(c => USES.includes(c))) || !/^[0-9]$/.test(f[22]) || !/^[0-9]$/.test(f[24]) || !/^[0-9]$/.test(f[26]) ||
        f[23].length > 23 || f[25].length > 23 || f[0].length > 11 || f[1].length > 7 || !fac || !(f[12] in MINDS) || !(f[18] in LIGHTS) ||
        !(f[19] in NATURES) || !/^[1-6]$/.test(f[15]) || !/^(body|bones)$/.test(f[21])) bad();
    out.write(f[0], at, 'latin1');
    out.write(f[1], at + 12, 'latin1');
    const sq = ft => {                          // (A distance's feet made the map's squares, once: in fives)
      if (!(+ft >= 0) || +ft % SQ_FT || +ft > 255 * SQ_FT)
        throw new Error(`dq0d/kinds.txt: line ${i + 1}: ${ft}: a distance in feet, a square's ${SQ_FT} each`);
      return +ft / SQ_FT;
    };
    const [d0, d1] = pair(f[4]), [n0, n1] = pair(f[5]), [sl, sd] = f[8].split('-').map(sq);
    const flags = [...f[2]].reduce((a, c) => a | (WAYS[c] || 0), 0) | (f[21] === 'bones' ? K_BONES : 0) |
      (+f[26] >= NOSE_HUNTS ? K_NOSE : 0);
    if (![...f[2]].every(c => c in WAYS || c in HELP || c === '-')) bad();
    const styles = [...f[3]].reduce((a, c) => a | (1 << STYLES[c]), 0) | [...f[2]].reduce((a, c) => a | (HELP[c] || 0), 0);
    const arms = f[20].split(/\s+/).reduce((a, w) => {
      if (ARMS.indexOf(w) < 0) bad();
      return a | 1 << ARMS.indexOf(w);
    }, 0);
    [flags, styles, d0, d1, n0, n1, +f[6], sq(f[7]), sl, sd, sq(f[9]), +f[10], fac, MINDS[f[12]], +f[13] & 0xFF, +f[14],
      +f[15] | NATURES[f[19]] << 3 | LIGHTS[f[18]] << 6, bits(f[16], LANDS, 'land'), bits(f[17], CLIMATES, 'climate'),
      arms].forEach((v, k) => { out[at + 20 + k] = v; });
  });
  const rel = names.map(() => names.map(() => AT.i)), base = KREC * (kinds.length + 1);
  facs.forEach((f, i) => {
    if (f.length !== 4 || f[0].length > 11 || f[1].length > 8 || !(f[2] in AT))
      throw new Error(`dq0d/factions.txt: line ${i + 1}: ${f.join(' | ')}`);
    rel[i][i] = AT.f;
    f[3].split(',').map(s => s.trim()).filter(s => s && s !== '-').forEach(s => {
      const [n, a] = s.split(/\s+/), j = names.indexOf(n);
      if (j < 0 || !(a in AT)) throw new Error(`dq0d/factions.txt: line ${i + 1}: ${s}`);
      rel[i][j] = rel[j][i] = Math.min(rel[i][j], rel[j][i], AT[a]);   // (The worse of the two ways)
    });
  });
  facs.forEach((f, i) => {
    const at = base + FREC * (i + 1);
    out.write(f[0], at, 'latin1');
    if (f[1] !== '-') out.write(f[1], at + 12, 'latin1');
    out[at + 21] = AT[f[2]];                    // (Its tongue 8 letters, 2026-10-29: "sindarin")
    rel[i].forEach((v, j) => { if (j + 1 < NFACT) out[at + 22 + j + 1] = v; });   // (A stand-in's: the first 7's)
    out[at + 22] = AT.i;                         // (To none: indifferent)
  });
  kinds.forEach((f, i) => {                     // (Each kind's belongings' ways: keeps, standing, its home's uses)
    const at = KREC * (kinds.length + 1) + FREC * (facs.length + 1) + XREC * (i + 1);
    out[at] = KEEPS.indexOf(f[27]);
    out[at + 1] = +f[29];
    for (let k = 0; k < 3; k++) out[at + 2 + k] = f[28] !== '*' && k < f[28].length ? USES.indexOf(f[28][k]) : 0xFF;
    out[at + 5] = BODIES.indexOf(f[30]);        // (Its body: hub.h's struct actor's body, BD_*)
    out[at + 6] = RANKS[f[31]];                 // (Its rank: the morale's, 2026-10-30)
    out[at + 7] = f[32] === 'f' ? 0x20 : +f[32][0] | (f[32][1] === 's' ? 0x10 : 0);   // (Its way with water: dq0d.c's
                                                //   WA_*, the deepest it wades, swims, flies; 2026-10-31)
    out[at + 8] = DAYS.indexOf(f[33]);          // (Its day and its work's room: daily life, 2026-10-31: dq0d.c's DY_*,
    out[at + 9] = f[34] === '-' ? 0xFF : USES.indexOf(f[34]);   //   world.h's U_*, 0xFF none)
    out[at + 10] = f[35] === '-' ? 0 : [...f[35]].reduce((a, c) => a | 1 << PASTIMES.indexOf(c), 0);   // (Its pastimes: a bit
                                                //   each, level.h's PT_*, 2026-10-31)
    // (Its prey, the user's of 2026-12-04, one19b's: a byte a kind after the dkx records, the first none, dq0d.c's
    //   PY_*: the least size, the most (no bigger than itself), folk among them; 0 none)
    const p = /^([1-6])-([1-6])(f?)$/.exec(f[36]);
    if (p && (+p[1] > +p[2] || +p[2] > +f[15])) throw new Error('dq0d/kinds.txt: ' + f[0] + ': its prey bigger than itself');
    out[KREC * (kinds.length + 1) + FREC * (facs.length + 1) + XREC * (kinds.length + 1) + i + 1] = p ? +p[1] | +p[2] << 3 | (p[3] ? 0x40 : 0) : 0;
  });

  // The kinds' traces (dq0tr.dat): each one's name, tread, smell, nose and size, its marks' words and its scent's (each
  // 0-ended, "" none); the first the character's own (its marks and its tread by its footwear, the world's: these bare
  // feet's tread, its smell and its nose its own)
  const tout = Buffer.alloc(TREC * (kinds.length + 1));
  const trace = (at, name, tread, smell, nose, size, marks, scent) => {
    tout.write(name, at, 'latin1');
    [tread, smell, nose, size].forEach((v, k) => { tout[at + 12 + k] = v; });
    if (marks !== '-') tout.write(marks, at + 16, 'latin1');
    if (scent !== '-') tout.write(scent, at + 40, 'latin1');
  };
  trace(0, '', 2, 3, 2, 4, 'bare feet', 'a smell of sweat');
  kinds.forEach((f, i) => trace(TREC * (i + 1), f[0], +f[22], +f[24], +f[26], +f[15], f[23], f[25]));
  fs.writeFileSync(path.join(objdir, '..', 'dq0tr.dat'), tout);
  // (The noses by kind, the character's first, then its smell, at dq0d.dat's end, SND_KINDS + 1 bytes (hub.h's): what the denizens want of the
  // traces' file, without its open and its reads as the game starts, 2026-11-04)
  const noses = Buffer.alloc(SND_KINDS + 1);
  for (let n = 0; n < SND_KINDS && TREC * n < tout.length; n++) noses[n] = tout[TREC * n + 14];
  noses[SND_KINDS] = tout[13];
  fs.writeFileSync(path.join(objdir, '..', 'dq0d.dat'), Buffer.concat([out, noses]));

  // Each world's lore
  const made = {};
  for (const w of WORLD.names()) made[w] = lore(w, keys, path.join(objdir, '..', 'worlds', w));
  fs.copyFileSync(path.join(objdir, '..', 'worlds', WORLD.DEFAULT, 'gods.txt'), path.join(objdir, '..', 'dq0g.txt'));
  return { kinds: kinds.length, factions: facs.length, worlds: made };
}

// A world's lore (its folder's peoples.txt and deities.txt) made its peoples.dat, deities.dat and gods.txt, in out; keys the
// bestiary's kinds.  OUT: how many deities and peoples
function lore(world, keys, out) {
  const dir = WORLD.dir(world), dq = 'worlds/' + world + '/deities.txt', pq = 'worlds/' + world + '/peoples.txt';
  fs.mkdirSync(out, { recursive: true });
  // The deities (deities.dat), first: the peoples name them
  const ds = blocks(path.join(dir, 'deities.txt'), 'deity'), dnames = ds.map(d => d.f.deity[0]);
  if (ds.length >= 16) throw new Error(dq + ': more than 15 deities');
  const dw = words(LREC * (ds.length + 1)), dout = Buffer.alloc(LREC * (ds.length + 1));
  dout[0] = ds.length + 1;
  const dbits = (v, what, n) => v === '-' ? 0 : v.split(/\s+/).reduce((a, w) => {
    if (dnames.indexOf(w) < 0) throw new Error(`${dq}: line ${n}: ${what}: no deity ${w}`);
    return a | 1 << (dnames.indexOf(w) + 1);
  }, 0);
  ds.forEach((d, i) => {
    const at = LREC * (i + 1), f = d.f, bad = w => { throw new Error(`${dq}: line ${d.n}: ${w}`); };
    for (const k of ['deity', 'title', 'domains', 'temper', 'followers', 'rite', 'feast', 'number', 'colours', 'sign',
      'temple', 'burial', 'servants', 'enemies']) if (!f[k]) bad('no ' + k);
    if (!/^[A-Z][a-z]{1,10}$/.test(f.deity[0])) bad('its name: one word, 11 letters at most');
    dout.write(f.deity[0], at, 'latin1');
    const dom = f.domains[0].split(/\s+/).reduce((a, w) => {
      if (DOMAINS.indexOf(w) < 0) bad('no domain ' + w);
      return (a | 1 << DOMAINS.indexOf(w)) >>> 0;
    }, 0);
    dout.writeUInt32LE(dom, at + 12);
    if (GOOD.indexOf(f.temper[0]) < 0 || ORDER.indexOf(f.temper[1]) < 0) bad('its temper');
    dout[at + 16] = GOOD.indexOf(f.temper[0]);
    dout[at + 17] = ORDER.indexOf(f.temper[1]);
    dout[at + 18] = +f.number[0];
    dout[at + 19] = f.rite[0] === '-' ? 0 : +f.rite[0];
    if (BURIALS.indexOf(f.burial[0]) < 0) bad('its burial');
    dout[at + 20] = BURIALS.indexOf(f.burial[0]);
    dout.writeUInt16LE(dbits(f.enemies[0], 'its enemies', d.n), at + 22);
    dout.writeUInt32LE(f.servants[0] === '-' ? 0 : f.servants[0].split(/\s+/).reduce((a, k) => {
      if (keys.indexOf(k) < 0) bad('no kind ' + k);
      return (a | 1 << (keys.indexOf(k) + 1)) >>> 0;
    }, 0), at + 24);
    [f.title[0], f.followers[0], f.rite[1], f.feast[0], f.colours[0], f.sign[0], f.temple[0]]
      .forEach((s, k) => dout.writeUInt16LE(dw.add(s), at + 28 + 2 * k));
  });
  fs.writeFileSync(path.join(out, 'deities.dat'), Buffer.concat([dout, dw.data]));
  // (Their names, the commands' words: in small letters, as the parser's tokens are (dq0c's tokenize); "Imma" as written
  // was never matched, "beseech Imma" not understood, till 2026-11-21)
  fs.writeFileSync(path.join(out, 'gods.txt'), dnames.map(n => n.toLowerCase()).join(' '), 'latin1');

  // The peoples (peoples.dat)
  const ps = blocks(path.join(dir, 'peoples.txt'), 'people');
  const pw = words(LREC * (ps.length + 1)), pout = Buffer.alloc(LREC * (ps.length + 1));
  pout[0] = ps.length + 1;
  ps.forEach((p, i) => {
    const at = LREC * (i + 1), f = p.f, bad = w => { throw new Error(`${pq}: line ${p.n}: ${w}`); };
    for (const k of ['people', 'kinds', 'tongue', 'lands', 'climate', 'builds', 'styles', 'deities', 'walls', 'doors',
      'light', 'marks', 'rooms', 'uses']) if (!f[k]) bad('no ' + k);
    if (f.people[0].length > 23 || !f.people[1] || f.people[1].length > 7 || f.tongue[0].length > 7) bad('its name');
    pout.write(f.people[0], at, 'latin1');
    pout.write(f.people[1], at + 24, 'latin1');
    const ks = f.kinds[0] === '-' ? [] : f.kinds[0].split(/\s+/);
    if (ks.length > 4) bad('more than 4 kinds');
    ks.forEach((k, j) => { if (keys.indexOf(k) < 0) bad('no kind ' + k); pout[at + 32 + j] = keys.indexOf(k) + 1; });
    pout.write(f.tongue[0], at + 36, 'latin1');
    pout[at + 44] = f.builds[0].split(/\s+/).reduce((a, w) => {
      if (PURPOSES.indexOf(w) < 0) bad('no purpose ' + w);
      return a | 1 << PURPOSES.indexOf(w);
    }, 0);
    pout[at + 45] = f.styles[0].split(/\s+/).reduce((a, w) => {
      if (!(w in STYLES)) bad('no style ' + w);
      return a | 1 << STYLES[w];
    }, 0);
    pout.writeUInt16LE(dbits(f.deities[0], 'its deities', p.n), at + 46);
    pout[at + 48] = bits(f.lands[0].replace(/\s+/g, ''), LANDS, 'peoples.txt: lands');
    pout[at + 49] = bits(f.climate[0].replace(/\s+/g, ''), CLIMATES, 'peoples.txt: climate');
    [f.walls[0], f.doors[0], f.light[0], f.marks[0]].forEach((s, k) => pout.writeUInt16LE(pw.add(s), at + 50 + 2 * k));
    if (f.rooms.length !== 8 || f.uses.length !== 12) bad('eight rooms\' words and twelve uses\'');
    if (f.rooms.concat(f.uses).some(w => !w || w.length > 15)) bad('a room\'s word: 15 letters at most');
    pout.writeUInt16LE(pw.list(f.rooms), at + 58);
    pout.writeUInt16LE(pw.list(f.uses), at + 60);
  });
  fs.writeFileSync(path.join(out, 'peoples.dat'), Buffer.concat([pout, pw.data]));
  return { deities: ds.length, peoples: ps.length };
}

module.exports = { build };
