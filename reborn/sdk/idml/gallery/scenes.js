// scenes.js - the gallery's pictures, as sums: each scene gives the light at a place of its picture, x 0 to 4 and y 0 to 3, as
// [red, green, blue] from 0 to 1.  pics.js makes the BMX files of them.  All are worked out here, so they're nobody else's.
'use strict';
const { sin, cos, abs, floor, max, min, hypot, sqrt, exp, PI, atan2 } = Math;
const clamp = (v, a = 0, b = 1) => max(a, min(b, v)), mix = (a, b, t) => a + (b - a) * t, smooth = (a, b, v) => { const t = clamp((v - a) / (b - a)); return t * t * (3 - 2 * t); };
const blend = (p, q, t) => [mix(p[0], q[0], t), mix(p[1], q[1], t), mix(p[2], q[2], t)], scale = (p, k) => [p[0] * k, p[1] * k, p[2] * k], add = (p, q) => [p[0] + q[0], p[1] + q[1], p[2] + q[2]];
const ramp = (stops, t) => { for (let i = 1; i < stops.length; i++) if (t <= stops[i][0] || i === stops.length - 1) return blend(stops[i - 1][1], stops[i][1], clamp((t - stops[i - 1][0]) / (stops[i][0] - stops[i - 1][0]))); };
// Chance, the same each time: a number from 0 to 1 for a pair of whole ones; noise between them; and noise on noise
const chance = (x, y = 0, k = 0) => { let h = Math.imul(x | 0, 374761393) + Math.imul(y | 0, 668265263) + Math.imul(k | 0, 2147483647) | 0; h = Math.imul(h ^ h >>> 13, 1274126177); h = Math.imul(h ^ h >>> 16, 2246822519); return ((h ^ h >>> 15) >>> 0) / 4294967296; };
const noise = (x, y, k = 0) => { const i = floor(x), j = floor(y), u = smooth(0, 1, x - i), v = smooth(0, 1, y - j); return mix(mix(chance(i, j, k), chance(i + 1, j, k), u), mix(chance(i, j + 1, k), chance(i + 1, j + 1, k), u), v); };
const cloud = (x, y, n = 5, k = 0) => { let s = 0, a = 0.5, t = 0; for (let i = 0; i < n; i++) { s += a * noise(x, y, k + i); t += a; a /= 2; x = x * 2.03 + 7.1; y = y * 2.03 + 3.7; } return s / t; };
// Stars: one in some of the squares of a net, a few of them big
const stars = (x, y, many = 0.12, k = 0) => {
  let s = 0;
  for (const [net, part] of [[22, many], [9, many * 0.6]]) for (let i = -1; i < 2; i++) for (let j = -1; j < 2; j++) {
    const a = floor(x * net) + i, b = floor(y * net) + j;
    if (chance(a, b, k + net) > part) continue;
    const d = hypot(x - (a + chance(a, b, k + 1)) / net, y - (b + chance(a, b, k + 2)) / net), r = (0.4 + chance(a, b, k + 3)) * (net === 9 ? 0.014 : 0.008);
    s += exp(-d * d / (r * r)) * (0.5 + chance(a, b, k + 4) * 0.8);
  }
  return s;
};

// A planet with rings, and its moon
function planet(x, y) {
  let c = add([0.01, 0.012, 0.04], scale(blend([0.10, 0.05, 0.22], [0.02, 0.12, 0.2], x / 4), smooth(0.45, 0.95, cloud(x * 0.9, y * 0.9 + 4)) * 0.7));
  const st = stars(x, y, 0.08); c = add(c, [st, st * 0.95, st * 0.85]);
  const L = [-0.62, -0.42, 0.66], X = 1.95, Y = 1.55, R = 0.86, tilt = -0.32, ct = cos(tilt), sn = sin(tilt);
  const u = ((x - X) * ct + (y - Y) * sn) / R, v = (-(x - X) * sn + (y - Y) * ct) / R, flat = 0.27, d = u * u + v * v;
  const lx = L[0] * ct + L[1] * sn, ly = -L[0] * sn + L[1] * ct, lz = L[2];
  const ringAt = q => (q < 1.28 || q > 2.25 ? 0 : (q > 1.78 && q < 1.87 ? 0.06 : 0.35 + 0.65 * noise(q * 38, 1, 5)) * smooth(1.28, 1.36, q) * (1 - smooth(2.17, 2.25, q)));
  const q = hypot(u, v / flat), ring = ringAt(q);
  // The rings' light: in the planet's shadow behind it
  const along = u * lx + v / flat * 0.55, side = abs(u * 0.55 - v / flat * lx) / 0.83, dark = along < 0 ? mix(0.12, 1, smooth(0.9, 1.04, side)) : 1;
  const ringC = scale(ramp([[1.28, [0.55, 0.42, 0.34]], [1.6, [0.95, 0.82, 0.62]], [1.8, [0.8, 0.7, 0.6]], [2.25, [0.62, 0.6, 0.66]]], q), dark);
  const behind = v < 0;
  if (behind && ring > 0) c = blend(c, ringC, ring * 0.92);
  if (d < 1) {
    const z = sqrt(1 - d), lat = v * 0.97 - z * 0.2, wave = cloud(u * 2.2 + z, lat * 7, 4, 9) - 0.5, band = lat * 5.2 + wave * 1.1;
    let s = ramp([[-1, [0.70, 0.40, 0.26]], [-0.45, [0.96, 0.76, 0.50]], [0, [0.86, 0.52, 0.30]], [0.4, [1, 0.88, 0.66]], [1, [0.62, 0.34, 0.26]]], sin(band * 2.1) * 0.7 + sin(band * 5.3 + 1) * 0.3);
    const spot = hypot((u - 0.1) * 1.0, (lat - 0.36) * 2.1); s = blend([0.78, 0.25, 0.14], s, smooth(0.1, 0.2, spot));
    const sun = max(0, u * lx + v * ly + z * lz), edge = clamp((1 - sqrt(d)) * 90);
    const cast = ringAt(1.28 + clamp((v + 0.34 - u * 0.08) / 0.2) * 0.97) * (abs(v + 0.24) < 0.1 ? 0.55 : 0);   // (The rings' shadow on it)
    s = scale(s, (0.03 + 1.12 * sun ** 0.85) * (1 - cast));
    s = add(s, scale([0.9, 0.6, 0.4], (1 - z) ** 4 * sun * 0.5));
    c = blend(c, s, edge);
  }
  if (!behind && ring > 0) c = blend(c, ringC, ring * 0.94);
  const mu = (x - 3.38) / 0.24, mv = (y - 0.62) / 0.24, md = mu * mu + mv * mv;
  if (md < 1) {
    const z = sqrt(1 - md); let g = 0.62 + 0.4 * (cloud(mu * 2.4 + 5, mv * 2.4, 4, 3) - 0.5), n = 0;
    for (const [a, b, r] of [[-0.3, -0.2, 0.26], [0.3, 0.25, 0.2], [-0.1, 0.5, 0.16], [0.35, -0.4, 0.13], [-0.6, 0.25, 0.12]]) { const e = hypot(mu - a, mv - b) / r; if (e < 1.15) { n += e < 0.85 ? 0 : 0.2; g *= e < 0.9 ? 0.78 : 1.12; } }
    const sun = max(0, mu * L[0] + mv * L[1] + z * L[2]);
    c = blend(c, scale([g, g * 0.97, g * 1.02], 0.02 + 1.15 * sun), clamp((1 - sqrt(md)) * 30));
  }
  return c;
}

// Mountains, one behind another, and the sun going down over a lake
const ridge = (x, k) => { const [base, high, fine] = [[1.42, 0.62, 1.1], [1.52, 0.5, 1.6], [1.66, 0.36, 2.3], [1.79, 0.2, 3.4]][k]; return base - high * (cloud(x * fine + k * 9.3, k * 5, 6, k * 11) - 0.32) * 1.5; };
function sky(x, y) {
  let c = ramp([[0, [0.10, 0.09, 0.30]], [0.55, [0.38, 0.17, 0.44]], [1.05, [0.86, 0.33, 0.36]], [1.45, [1, 0.62, 0.30]], [1.8, [1, 0.86, 0.50]]], y);
  const d = hypot(x - 2.55, y - 1.24);
  c = add(c, scale([1, 0.55, 0.2], exp(-d * 2.1) * 0.55));
  const w = cloud(x * 1.1 + 3, y * 5.5, 5, 21), t = smooth(0.52, 0.75, w) * smooth(0.1, 0.6, y);
  c = blend(c, blend([0.55, 0.2, 0.42], [1, 0.72, 0.42], smooth(0.4, 1.3, y)), t * 0.75);
  if (d < 0.25) c = blend(c, [1, 0.96, 0.74], smooth(0.25, 0.235, d));
  return add(c, scale([1, 1, 1], stars(x, y, 0.05, 40) * smooth(0.7, 0.1, y) * 0.8));
}
function land(x, y) {
  let c = sky(x, y);
  for (let k = 0; k < 4; k++) {
    const top = ridge(x, k); if (y < top) continue;
    const far = [[0.60, 0.30, 0.46], [0.40, 0.19, 0.38], [0.22, 0.11, 0.28], [0.08, 0.05, 0.14]][k], slope = ridge(x + 0.02, k) - ridge(x - 0.02, k);
    c = add(blend(far, [0.98, 0.55, 0.36], (3 - k) * 0.1 * smooth(top, 1.9, y)), scale([0.5, 0.22, 0.1], clamp((x < 2.55 ? -slope : slope) * 6) * (0.35 - k * 0.08) * smooth(top + 0.4, top, y)));
  }
  return c;
}
function sunset(x, y) {
  const shore = 1.86;
  if (y < shore) return land(x, y);
  const deep = (y - shore) / (3 - shore), wave = sin((y - shore) ** 0.6 * 95 + cloud(x * 3, y * 14, 3, 8) * 9), wob = wave * (0.012 + deep * 0.05);
  let c = scale(land(x + wob, shore - (y - shore) * 1.35 + wob * 0.8), 0.72 - deep * 0.18);
  c = blend(c, [0.10, 0.08, 0.26], 0.12 + deep * 0.35);
  const path = exp(-(((x - 2.55) / (0.11 + deep * 0.42)) ** 2)); c = add(c, scale([1, 0.62, 0.28], path * smooth(0.15, 0.95, wave) * 0.85));
  // Reeds, and a boat
  const near = (px, py, r) => smooth(r, r * 0.5, hypot(x - px, y - py));
  for (let i = 0; i < 26; i++) {
    const at = 0.05 + chance(i, 1, 60) * 0.95, h = 0.45 + chance(i, 2, 60) * 0.75, lean = (chance(i, 3, 60) - 0.35) * 0.35, t = (3 - y) / h;
    if (t < 0 || t > 1.06) continue;
    const mid = at + lean * t * t, w = t > 0.8 && i % 3 === 0 ? 0.021 : 0.011 * (1.1 - t);
    c = blend(c, [0.05, 0.03, 0.09], smooth(w, w * 0.5, abs(x - mid)));
  }
  const bx = x - 3.2, by = y - 2.2, hull = by > 0 && by < 0.075 && abs(bx) < 0.27 - by * 1.3, sail = by <= -0.015 && by > -0.52 && bx > 0.01 && bx < (by + 0.52) * 0.42, jib = by <= -0.03 && by > -0.43 && bx < -0.015 && bx > -(by + 0.43) * 0.36, mast = abs(bx + 0.002) < 0.008 && by < 0.02 && by > -0.56;
  if (hull || mast) c = [0.10, 0.05, 0.13]; else if (sail) c = [0.98, 0.80, 0.62]; else if (jib) c = [0.80, 0.52, 0.50];
  if (by > 0.075 && by < 0.4 && abs(bx + wob) < 0.2 - by * 0.4) c = scale(c, 0.62);
  return c;
}

// A city at night, on its river
const TOWERS = (() => {
  const rows = [];
  for (let r = 0; r < 3; r++) { const out = []; for (let x = -0.1, i = 0; x < 4.1; i++) { const w = 0.16 + chance(i, r, 70) * 0.22, hill = 0.5 + 0.5 * cos((x - 2.1) * 1.1); out.push({ x, w, h: (0.35 + chance(i, r, 71) * 0.75) * (1.15 - r * 0.24) * (0.5 + hill * 0.75), kind: floor(chance(i, r, 72) * 4), i, r }); x += w + (r === 2 ? chance(i, r, 73) * 0.09 : 0.01); } rows.push(out); }
  return rows;
})();
const BANK = 2.06;
function skyline(x, y) {
  let c = ramp([[0, [0.015, 0.02, 0.085]], [1.2, [0.07, 0.06, 0.22]], [2.1, [0.38, 0.17, 0.34]]], y);
  const st = stars(x, y, 0.1, 80) * smooth(1.5, 0.3, y); c = add(c, [st, st, st]);
  const d = hypot(x - 0.78, y - 0.55), m = hypot(x - 0.88, y - 0.5); c = add(c, scale([0.35, 0.36, 0.5], exp(-d * 2.6)));
  if (d < 0.23) c = blend(c, m < 0.215 ? add(c, [0.02, 0.02, 0.03]) : [1, 0.98, 0.86], smooth(0.23, 0.22, d));
  for (const row of TOWERS) for (const t of row) {
    if (x < t.x || x > t.x + t.w) continue;
    const top = BANK - t.h, u = (x - t.x) / t.w, roof = t.kind === 1 ? top + abs(u - 0.5) * 0.16 : t.kind === 2 && abs(u - 0.5) < 0.25 ? top - 0.07 : top;
    if (t.kind === 3 && t.r > 0 && abs(u - 0.5) < 0.03 && y > top - 0.22 && y < top) { c = [0.12, 0.1, 0.2]; if (y < top - 0.2) c = [1, 0.2, 0.15]; continue; }
    if (y < roof) continue;
    c = blend([[0.15, 0.11, 0.27], [0.085, 0.07, 0.18], [0.035, 0.035, 0.09]][t.r], [0.3, 0.16, 0.32], smooth(top, BANK, y) * (0.4 - t.r * 0.12));
    if (u > 0.93) c = scale(c, 1.5);
    const nw = max(3, floor(t.w / 0.045)), a = u * nw, b = (y - top - 0.04) / 0.058, fa = a - floor(a), fb = b - floor(b);
    if (b > 0 && y < BANK - 0.05 && fa > 0.25 && fa < 0.78 && fb > 0.25 && fb < 0.75) {
      const v = chance(floor(a) + t.i * 31, floor(b), 90 + t.r), floorLit = chance(t.i, floor(b), 95 + t.r) > 0.85;
      if (v > 0.6 || floorLit) c = scale(v > 0.93 ? [0.6, 0.86, 1] : v > 0.8 ? [1, 0.93, 0.68] : [1, 0.74, 0.34], t.r === 0 ? 0.6 : t.r === 1 ? 0.85 : 1); else c = scale(c, 0.7);
    }
  }
  return c;
}
function city(x, y) {
  // A bridge's lamps, and the river, which has it all upside down
  const deck = BANK + 0.035;
  if (y < deck) return skyline(x, y);
  if (y < deck + 0.045) { const l = abs((x * 5) % 1 - 0.5); return l < 0.07 ? [1, 0.86, 0.5] : [0.05, 0.045, 0.1]; }
  const e = max(0, y - deck - 0.045), wob = (sin(e ** 0.7 * 88 + cloud(x * 5, y * 18, 3, 5) * 8) * 0.5 + noise(x * 30, y * 60, 2) - 0.5) * (0.018 + e * 0.05);
  let c = [0, 0, 0]; for (const k of [0, 1, 2, 3]) c = add(c, scale(skyline(clamp(x + wob, 0, 4), BANK - e * 1.55 - k * 0.035 + wob), 0.25));
  const lamp = exp(-(((((x + wob * 2) * 5) % 1 + 1) % 1 - 0.5) ** 2) * 60) * exp(-e * 3.2);
  return add(blend(scale(c, 0.8), [0.03, 0.04, 0.13], 0.25 + e * 0.2), scale([1, 0.7, 0.3], lamp * 0.75));
}

// Balls like mirrors, on a chessboard: rays followed as far as five of them
const BALLS = [[-1.05, 0.85, 4.6, 0.85, [1, 0.32, 0.25], 0.35], [0.95, 1.1, 5.4, 1.1, [0.9, 0.95, 1], 0.82], [0.2, 0.42, 3.35, 0.42, [0.25, 0.75, 1], 0.4], [-2.35, 0.5, 5.9, 0.5, [1, 0.8, 0.25], 0.4], [2.35, 0.4, 3.9, 0.4, [0.45, 1, 0.45], 0.4], [-0.62, 0.24, 2.85, 0.24, [1, 0.5, 0.95], 0.35]];
const dot = (a, b) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2], unit = a => scale(a, 1 / sqrt(dot(a, a))), SUN = unit([-0.55, 0.85, -0.5]);
function hit(o, d) {
  let t = 1e9, ball = null;
  for (const b of BALLS) { const p = [o[0] - b[0], o[1] - b[1], o[2] - b[2]], k = dot(p, d), q = k * k - dot(p, p) + b[3] * b[3]; if (q <= 0) continue; const s = -k - sqrt(q); if (s > 1e-4 && s < t) { t = s; ball = b; } }
  if (d[1] < -1e-5) { const s = -o[1] / d[1]; if (s > 1e-4 && s < t) return { t: s, ball: null }; }
  return ball ? { t, ball } : null;
}
function ray(o, d, left) {
  const h = hit(o, d);
  if (!h) { const t = clamp(d[1] * 1.7); return add(ramp([[0, [0.98, 0.80, 0.62]], [0.25, [0.62, 0.68, 0.92]], [1, [0.12, 0.24, 0.62]]], t), scale([1, 0.9, 0.7], max(0, dot(d, SUN)) ** 90)); }
  const p = add(o, scale(d, h.t)), n = h.ball ? unit([p[0] - h.ball[0], p[1] - h.ball[1], p[2] - h.ball[2]]) : [0, 1, 0];
  const lit = hit(add(p, scale(n, 1e-3)), SUN) ? 0 : max(0, dot(n, SUN)), mirror = h.ball ? h.ball[5] : 0.16;
  let c = h.ball ? h.ball[4] : (floor(p[0] * 1.15 + 100) + floor(p[2] * 1.15)) & 1 ? [0.92, 0.90, 0.84] : [0.16, 0.13, 0.28];
  c = scale(c, 0.2 + 0.85 * lit);
  if (left) c = blend(c, ray(add(p, scale(n, 1e-3)), add(d, scale(n, -2 * dot(d, n))), left - 1), h.ball ? mirror + (1 - mirror) * (1 + dot(d, n)) ** 5 : mirror);
  if (h.ball && lit) c = add(c, scale([1, 1, 1], max(0, dot(unit(add(SUN, scale(d, -1))), n)) ** 160));
  return h.ball ? c : blend(c, [0.98, 0.80, 0.62], smooth(7, 34, h.t));
}
const balls = (x, y) => ray([0, 1.25, -1.6], unit([(x - 2) * 0.62, (1.5 - y) * 0.62 - 0.16, 2]), 4);

// A cloud of gas, with its stars
function nebula(x, y) {
  const a = cloud(x * 0.9, y * 0.9, 5, 100), b = cloud(x * 0.9 + 5, y * 0.9 + 2, 5, 110), u = x + a * 1.6, v = y + b * 1.6;
  const gas = cloud(u * 1.05 + 1, v * 1.05, 6, 120), dust = cloud(u * 1.5 + 9, v * 1.5 + 4, 6, 130), fade = exp(-((hypot((x - 2.05) * 0.72, y - 1.5) / 1.25) ** 2));
  const t = clamp((gas - 0.3) * 2.3) * fade;
  let c = add([0.012, 0.01, 0.035], ramp([[0, [0, 0, 0]], [0.25, [0.22, 0.04, 0.30]], [0.5, [0.75, 0.14, 0.36]], [0.72, [1, 0.50, 0.30]], [1, [1, 0.94, 0.72]]], t));
  c = add(c, scale([0.05, 0.42, 0.62], clamp((b - 0.42) * 3.2) * fade * 0.9 * (1 - t * 0.6)));
  c = scale(c, 1 - smooth(0.52, 0.72, dust) * 0.82);
  const st = stars(x, y, 0.2, 140); c = add(c, [st, st * 0.94, st]);
  for (const [px, py, k, tint] of [[2.2, 1.35, 1, [1, 0.97, 0.9]], [1.3, 2.05, 0.55, [0.7, 0.86, 1]], [3.15, 0.8, 0.5, [1, 0.8, 0.6]], [0.65, 0.7, 0.42, [0.8, 0.9, 1]], [2.95, 2.3, 0.4, [1, 0.9, 0.8]]]) {
    const dx = abs(x - px), dy = abs(y - py), d = hypot(dx, dy);
    c = add(c, scale(tint, exp(-((d / (0.03 * k + 0.012)) ** 2)) * 1.3 + 0.2 * k * exp(-d * 9) + (exp(-dy * 160) * exp(-dx * 7 / k) + exp(-dx * 160) * exp(-dy * 7 / k)) * 0.75 * k));
  }
  return c;
}

// The Hydra, with its sixteen heads
const NECKS = Array.from({ length: 16 }, (_, i) => {
  const s = (i - 7.5) / 7.5, back = i % 2, reach = back ? 1.02 : 0.8, x3 = 2 + s * (back ? 1.5 : 1.46), y3 = (back ? 0.42 : 1.02) + s * s * (back ? 0.6 : 0.74) + (chance(i, 5, 200) - 0.5) * 0.12;
  const p = [[2 + s * 0.42, 2.62 - (1 - s * s) * 0.12], [2 + s * 1.0 * reach, 2.45 - (1 - abs(s)) * 0.35], [2 + s * 1.78, 1.66 + (1 - abs(s)) * 0.25], [x3, y3]];
  const pts = []; for (let k = 0; k <= 40; k++) { const t = k / 40, a = (1 - t) ** 3, b = 3 * t * (1 - t) ** 2, c = 3 * t * t * (1 - t), d = t ** 3; pts.push([a * p[0][0] + b * p[1][0] + c * p[2][0] + d * p[3][0], a * p[0][1] + b * p[1][1] + c * p[2][1] + d * p[3][1]]); }
  return { i, back, pts, x: x3, y: y3, way: s < 0 ? -1 : 1, w: back ? 0.062 : 0.076 };
});
function hydra(x, y) {
  let c = ramp([[0, [0.02, 0.07, 0.13]], [1.4, [0.05, 0.22, 0.26]], [2.35, [0.30, 0.46, 0.34]], [3, [0.42, 0.52, 0.34]]], y);
  c = add(c, scale([0.55, 0.62, 0.36], exp(-hypot((x - 2) * 0.8, y - 1.75) * 1.5) * 0.65)); c = scale(c, 0.86 + 0.28 * cloud(x * 1.4, y * 3, 4, 210));
  const water = 2.52 + 0.012 * sin(x * 22), green = back => (back ? [0.10, 0.40, 0.33] : [0.20, 0.66, 0.34]);
  const skin = (base, n, l, scaleAt) => { const lit = clamp(0.5 - n[0] * 0.35 - n[1] * 0.72), s = 0.82 + 0.18 * scaleAt; return add(scale(base, (0.22 + 1.1 * lit) * s), scale([0.7, 0.9, 0.5], lit ** 7 * 0.55)); };
  for (const back of [1, 0]) {
    if (!back) {                                              // The body, in front of the far necks
      const u = (x - 2) / 0.78, v = (y - 2.72) / 0.42, d = u * u + v * v;
      if (d < 1) c = skin(green(0), [u, v], 0, sin(x * 60) * sin(y * 60) > 0 ? 1 : 0);
    }
    for (const h of NECKS) {
      if (h.back !== back) continue;
      let best = 9, at = 0;
      if (x > min(h.x, 2) - 0.6 && x < max(h.x, 2) + 0.6 && y > h.y - 0.4) for (let k = 0; k < 40; k++) {
        const [ax, ay] = h.pts[k], [bx, by] = h.pts[k + 1], dx = bx - ax, dy = by - ay, t = clamp(((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)), px = x - ax - dx * t, py = y - ay - dy * t, d = hypot(px, py);
        if (d < best) { best = d; at = k + t; h.n = [px, py]; }
      }
      const w = h.w * mix(1.5, 0.82, at / 40);
      if (best < w * 1.16) {
        const belly = h.n[0] * -h.way > w * 0.25 && at > 6, sc = floor(at * 1.5) & 1;
        c = best > w ? [0.015, 0.05, 0.06] : skin(belly ? (back ? [0.42, 0.48, 0.28] : [0.80, 0.80, 0.42]) : green(back), scale(h.n, 1 / w), 0, belly ? (floor(at * 1.1) & 1 ? 1 : 0.2) : sc);
      }
    }
    for (const h of NECKS) {                                  // Its head: a skull, a snout, a jaw a little open, an eye and a crest
      if (h.back !== back) continue;
      const k = back ? 0.82 : 1, u = (x - h.x) * h.way / k, v = (y - h.y) / k, rot = 0.12 + (chance(h.i, 9, 200) - 0.5) * 0.5, a = u * cos(rot) + v * sin(rot), b = -u * sin(rot) + v * cos(rot);
      if (a < -0.24 || a > 0.42 || abs(b) > 0.26) continue;
      const skull = hypot(a / 0.125, b / 0.1), snout = a > 0 && a < 0.31 ? abs(b + 0.022 - a * 0.05) / (0.078 - a * 0.13) : 9, jb = b - 0.052 - a * 0.36, jaw = a > -0.02 && a < 0.25 ? abs(jb) / (0.034 - a * 0.07) : 9;
      const crest = a < 0.04 && a > -0.2 && b < 0 && b > -0.19 + abs(a + 0.06) * 0.9 && ((a * 26 + b * 7) % 1 + 1) % 1 < 0.62, tongue = a > 0.1 && a < 0.40 && abs(b - 0.055 - (a - 0.1) * 0.12 - (a > 0.32 ? (b > 0.055 + (a - 0.1) * 0.12 ? 1 : -1) * (a - 0.32) * 0.5 : 0)) < 0.009;
      if (crest && skull > 0.95) c = back ? [0.45, 0.16, 0.18] : [0.88, 0.30, 0.20];
      if (tongue) c = [0.92, 0.16, 0.24];
      const base = green(back), m = min(skull, snout, jaw);
      if (m < 1.2) c = m > 1 ? [0.015, 0.05, 0.06] : skin(base, [a * 2 * h.way, b * 8], 0, sin(a * 90) * sin(b * 90) > 0 ? 1 : 0.4);
      const teeth = a > 0.1 && a < 0.24 && b > 0.028 - (a - 0.1) * 0.28 && b < 0.05 - (a - 0.1) * 0.2 + 0.0 && ((a * 34) % 1) < 0.5; if (teeth) c = [0.96, 0.95, 0.84];
      const eye = hypot(a - 0.045, (b + 0.036) * 1.1); if (eye < 0.036) c = eye > 0.029 ? [0.02, 0.05, 0.05] : abs(a - 0.05) < 0.0075 ? [0.05, 0.02, 0.02] : [1, 0.84, 0.18];
      if (hypot(a - 0.275, b + 0.036) < 0.009) c = [0.02, 0.05, 0.05];
    }
  }
  if (y > water) { const e = y - water, r = sin(e ** 0.7 * 70 + sin(x * 9) * 1.4 + cloud(x * 4, y * 9, 3, 220) * 5); c = blend(blend(c, [0.05, 0.22, 0.24], 0.62 + e * 0.5), [0.62, 0.78, 0.50], smooth(0.55, 1, r) * 0.42); }
  return c;
}

module.exports = { planet, sunset, city, balls, nebula, hydra, cloud, noise, chance, clamp, mix, blend, smooth, ramp };
