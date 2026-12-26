// pointer.js - a mouse that points, for the emulator's screen in a page (view.js, the browser page's worker): told where
// the PC's mouse is on the VERA's 640 x 480 dots, it has the input controller's mouse (smc.js) move the Hydra's pointer
// there.  A PS/2 mouse says only how far it has moved, so the move is worked out from where the pointer is: vid's, the
// VERA's sprite 1, in its own dots (the text's columns x 8: with 40, one is two of the screen's).  Moves gathered from
// the page and no more would leave the pointer as far off as it was to begin with, and wherever the PC's mouse left
// the screen, though it came back somewhere else.
//   When the pointer can be believed: kdev looks at the controller till it has nothing, then has vid move the pointer,
//   and waits for that before it looks again.  So as it looks after having had nothing, all it was sent has been done.
//   Till then, and while a program has the chip to itself (its pointer's its own), it's where the last move left it.
// createPointer(smc, vera): at(x, y, buttons, wheel) (the buttons as smc.js's move has them).  Moves that wait are
// made one; each change of the buttons is kept, at its place.
'use strict';

const IMAGE = 0x1F820 >> 5;                                    // (vid's POINTER_ADDR: sprite 1 is its pointer, then)
const WAITING = 64;                                            // What may wait, if nothing takes it
const TRIES = 3;                                               // A pointer that isn't where it was sent: sent again

function createPointer(smc, vera) {
  let here = null, moved = false, buttons = 0;                 // The pointer's place, its own dots (null: not known); sent
  let scale = [128, 128, 0, 0];                                // The screen's, as vid last had it: vera.js's scale()
  let queue = [], goal = null, tries = 0;
  // vid's pointer: its place, and whether it's shown (not: never moved yet, turned off, or the chip is a program's)
  function shown() {
    const s = vera.sprites;
    if ((s[8] | (s[9] & 0x0F) << 8) !== IMAGE) return null;
    return { x: s[10] | (s[11] & 3) << 8, y: s[12] | (s[13] & 3) << 8, on: ((s[14] >> 2) & 3) !== 0 };
  }
  const dot = (at, i) => Math.max(0, Math.floor((at - scale[i + 2]) * scale[i] / 128));
  // What's asked for sent, as a move and the buttons: false if there was nothing to send
  function send(q) {
    const x = dot(q.x, 0), y = dot(q.y, 1);
    if (!here) here = { x, y };                                // (Nothing to go by: from here on, at least)
    const dx = x - here.x, dy = y - here.y;
    if (!dx && !dy && q.b === buttons && !q.w) return false;
    smc.move(dx, dy, q.b, q.w);
    here = { x, y }; buttons = q.b; moved = true;
    return true;
  }
  // The controller has no packet, and is asked for one.  QUIET: it had nothing the last time either
  smc.feed = quiet => {
    const p = shown();
    if (p && p.on) scale = vera.scale();
    if (p && quiet && (p.on || !moved)) here = { x: p.x, y: p.y };
    while (queue.length) {
      goal = queue.shift(); tries = TRIES;
      if (send(goal)) return;
    }
    if (!goal || !quiet || !p || !p.on) return;
    if (!tries-- || !send(goal)) goal = null;                  // (There, or it won't be: a program may move it now)
  };
  // The mouse has been started (its mode asked for): the Hydra's just been, so its pointer's as vid begins it
  smc.fresh = () => { queue = []; goal = here = null; moved = false; buttons = 0; };
  return {
    at(x, y, b = 0, w = 0) {
      x = Math.max(0, Math.min(639, x)); y = Math.max(0, Math.min(479, y));
      if (queue.length >= WAITING) queue = [];
      const last = queue[queue.length - 1], had = last ? last.b : buttons;
      if (last && last.move) { last.x = x; last.y = y; } else queue.push({ x, y, b: had, w: 0, move: true });
      if (b !== had || w) queue.push({ x, y, b, w });         // (Pressed where it is, not on the way there)
    },
  };
}

module.exports = { createPointer };
