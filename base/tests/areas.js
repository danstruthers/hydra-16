// ****************************************************************************
// areas.js - the base's tests' areas, for sim/test.js's --changed (sim/select.js: a path's rule, the first that
// matches, and the areas it affects).  The base's own: its tests file by entries, a test module by the tests that
// boot it (mod:NAME: their init or modules), a test program by the tests that name it, the samples their own, its README none; the rest of it (the kernel, the modules, the emulator,
// the tools) every test.  A system on the base (hydra-os/tests/areas.js) puts these after its own.
'use strict';

const rules = [
  ['base/tests/tests.js', ['entries', 'tiers']],
  ['base/tests/areas.js', ['*']],
  ['base/tests/lib/', ['entries', 'tiers']],
  ['base/tests/cards/', ['word:OLD_CARDS']],                  // (The fs test's old cards)
  ['base/tests/mod/argsum.inc', ['mod:t_args']],
  [/^base\/tests\/mod\/([^/]+)\//, ['mod:$1']],
  [/^base\/tests\/ram\/([^/]+)\//, ['word:$1']],              // (tests/ram/t_big: load)
  [/^base\/tests\/bank\/([^/]+)\//, ['word:$1']],             // (tests/bank/t_ckid: cbase)
  ['base/sdk/c/', ['cbase', 'tinyos']],                       // (The C library: t_c, tinyos's wc)
  ['base/samples/tinyos/', ['tinyos']],
  ['base/samples/counter/', ['mod:counter', 'tinyos']],       // (HydraOS's tools test has it too)
  ['base/tools/sdwrite.js', ['none']],                        // (The card writer: a person's)
  ['base/sim/boardcheck.js', ['none']],                       // (The emulated 2.0A board's own check, run by hand)
  [/^base\/(README\.md|.*\.md)$/, ['none']],
  ['base/bin/', ['none']],                                    // (The build's images, from the sources: theirs the rules)
  ['base/', ['*']],
];

// A test's areas: its modules' (mod:NAME), the base's
function areasOf(t) {
  const a = new Set(['base']);
  for (const m of [t.init, ...(t.modules || [])]) if (m) a.add('mod:' + m);
  for (const x of [].concat(t.area || [])) a.add(x);
  return a;
}

module.exports = { rules, areasOf };
