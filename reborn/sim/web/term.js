// term.js - the browser emulator's serial console: a terminal, the VT100 the tests hold the console against (base/sim/lib/vt.js),
// drawn on a canvas, with its selection and the wheel's scrollback.  page.js has the rest: its keys, the mouse and the clock.
'use strict';
const { VT } = require('../../../base/sim/lib/vt.js');

// The 16 colours (Windows Terminal's Campbell), and ISO-8859-15's characters where they aren't Latin-1's
const COLOURS = ['#0c0c0c', '#c50f1f', '#13a10e', '#c19c00', '#0037da', '#881798', '#3a96dd', '#cccccc',
  '#767676', '#e74856', '#16c60c', '#f9f1a5', '#3b78ff', '#b4009e', '#61d6d6', '#f2f2f2'];
const LATIN9 = { 0xA4: '€', 0xA6: 'Š', 0xA8: 'š', 0xB4: 'Ž', 0xB8: 'ž', 0xBC: 'Œ', 0xBD: 'œ', 0xBE: 'Ÿ' };
// The DEC Special Graphics ($5F-$7E: vt.js keeps them as 0-31)
const DEC = ' ◆▒␉␌␍␊°±␤␋┘┐┌└┼⎺⎻─⎼⎽├┤┴┬│≤≥π≠£·';
const glyph = c => c < 0x20 ? DEC[c] : LATIN9[c] || String.fromCharCode(c);

class Term extends VT {
  constructor(canvas, asked) {                                // (asked: called when the Hydra asks for the terminal's size)
    super({ cols: 80, rows: 24, scrollback: 1000 });
    this.asked = asked; this.cv = canvas; this.cx = canvas.getContext('2d');
    this.modes = {}; this.back = 0; this.sel = null; this.dirty = true; this.blink = true;
    this.font = '15px "Cascadia Mono", "Cascadia Code", Consolas, "DejaVu Sans Mono", Menlo, monospace';
  }
  reset() { super.reset(); this.modes = {}; this.back = 0; this.sel = null; this.dirty = true; }
  decMode(m, on) { this.modes[m] = on; super.decMode(m, on); }
  csiDo(f) {
    if (f === 't' && !this.priv && this.raw(0) === 18) return this.asked();   // (The Hydra asking the terminal's size)
    super.csiDo(f);
  }
  write(s) { super.write(s); this.back = 0; this.dirty = true; }
  size(cols, rows) {
    this.resize(cols, rows);
    const cx = this.cx, dpr = this.cv.ownerDocument.defaultView.devicePixelRatio || 1;
    cx.font = this.font;
    this.cw = Math.ceil(cx.measureText('M').width); this.ch = 19;
    this.cv.width = cols * this.cw * dpr; this.cv.height = rows * this.ch * dpr;
    this.cv.style.width = cols * this.cw + 'px';
    this.dpr = dpr; this.dirty = true;
  }
  allLines() { return [...this.sb, ...this.screen]; }
  // The rows shown: the screen, or back rows up into the scrollback
  view() { const all = this.allLines(), top = all.length - this.rows - this.back; return all.slice(top, top + this.rows); }
  draw() {
    if (!this.dirty) return;
    this.dirty = false;
    const cx = this.cx, cw = this.cw, ch = this.ch, rows = this.view(), focused = this.cv.ownerDocument.activeElement === this.cv;
    cx.setTransform(this.dpr, 0, 0, this.dpr, 0, 0);
    cx.font = this.font; cx.textBaseline = 'middle';
    const top = this.sb.length - this.back;
    for (let y = 0; y < this.rows; y++) {
      const row = rows[y] || [], dw = row.dw;
      cx.save();
      cx.beginPath(); cx.rect(0, y * ch, this.cols * cw, ch); cx.clip();
      cx.fillStyle = COLOURS[0]; cx.fillRect(0, y * ch, this.cols * cw, ch);
      const w = dw ? cw * 2 : cw, n = dw ? this.cols >> 1 : this.cols;
      for (let x = 0; x < n; x++) {
        const k = row[x] || { c: 0x20, a: 7, f: 0 };
        let fg = k.a & 15, bg = k.a >> 4;
        if (k.f & 1 && fg < 8) fg += 8;                       // (Bold: the bright colour)
        let rev = !!(k.f & 16) !== this.selected(top + y, x);
        if (rev) [fg, bg] = [bg, fg];
        if (bg) { cx.fillStyle = COLOURS[bg]; cx.fillRect(x * w, y * ch, w, ch); }
        if (k.f & 32 || k.f & 8 && !this.blink) continue;     // (Invisible, or blinking and off now, with the cursor; lines and all)
        if (k.c === 0x20 && !(k.f & 132)) continue;
        cx.fillStyle = COLOURS[fg];
        cx.globalAlpha = k.f & 2 ? 0.6 : 1;
        if (dw) {
          cx.save();
          const half = dw === 'DHT' ? 0 : dw === 'DHB' ? -ch : -ch / 2;
          cx.translate(x * w, y * ch + (dw === 'DW' ? 0 : half));
          cx.scale(2, dw === 'DW' ? 1 : 2);
          cx.fillText(glyph(k.c), 0, ch / 2);
          cx.restore();
        } else cx.fillText(glyph(k.c), x * cw, y * ch + ch / 2 + 1);
        if (k.f & 4) cx.fillRect(x * w, y * ch + ch - 2, w, 1);
        if (k.f & 128) cx.fillRect(x * w, y * ch + (ch >> 1) + 1, w, 1);
        cx.globalAlpha = 1;
      }
      cx.restore();
    }
    if (this.tcem && !this.back && this.blink) {             // The cursor: a block (an outline without the focus)
      const x = Math.min(this.x, this.cols - 1) * cw, y = this.y * ch;
      cx.fillStyle = cx.strokeStyle = '#e8e8e8';
      if (focused) { cx.globalAlpha = 0.65; cx.fillRect(x, y, cw, ch); cx.globalAlpha = 1; }
      else cx.strokeRect(x + 0.5, y + 0.5, cw - 1, ch - 1);
    }
  }
  // The selection: from one (line, column) to another, in all the lines' numbering
  selected(line, x) {
    const s = this.sel;
    if (!s) return false;
    let [a, b] = [s.from, s.to];
    if (a.line > b.line || a.line === b.line && a.x > b.x) [a, b] = [b, a];
    if (line < a.line || line > b.line) return false;
    return (line > a.line || x >= a.x) && (line < b.line || x <= b.x);
  }
  selText() {
    let [a, b] = [this.sel.from, this.sel.to];
    if (a.line > b.line || a.line === b.line && a.x > b.x) [a, b] = [b, a];
    const all = this.allLines(), out = [];
    for (let l = a.line; l <= b.line; l++) {
      const row = all[l] || [];
      out.push(row.slice(l === a.line ? a.x : 0, l === b.line ? b.x + 1 : row.length).map(k => glyph(k.c)).join('').replace(/ +$/, ''));
    }
    return out.join('\n');
  }
  allText() { return this.allLines().map(r => r.map(k => glyph(k.c)).join('').replace(/ +$/, '')).join('\n').replace(/\n+$/, '\n'); }
  cell(e) {                                                   // The cell under the mouse: { x, y } (0-based)
    const r = this.cv.getBoundingClientRect();
    return { x: Math.max(0, Math.min(this.cols - 1, Math.floor((e.clientX - r.left) / r.width * this.cols))),
      y: Math.max(0, Math.min(this.rows - 1, Math.floor((e.clientY - r.top) / r.height * this.rows))) };
  }
}

module.exports = { Term, LATIN9 };
