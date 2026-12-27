// ****************************************************************************
// tiers.js - the game's steps in the tiers of checks (sim/test.js --tier NAME: hydra-os/sim/tiers.js, which runs them after
// its own, from hydra-os/; hydra-os/tests/TESTING.md).
//   report   (after the suite's tests what's changed can affect, dq0answer at DQ0ANS_WAIT=0 among them) RULES=null's
//            meaning tests of them, and the parser's checks when the grammar's changed (GRAMMAR's paths)
//   lead     (after the whole suite on each board, dq0answer at 0) the game's tests on the Vera X on each board
//            (SCREEN=1), RULES=null's meaning tests, the soaks (soak.js -n 200; -n 60 -fight 0.8; -n 20 -life 3 -same),
//            dq0answer at DQ0ANS_WAIT=1 and 2, the parser's
// OUT: { env: the suite's own steps' environment, what(tier): said of them, steps(tier, { ref, soak, suite, node }) }
'use strict';
const { TOP } = require('../../where.js');

const TOOLS = '../games/dq0/tools/';                          // (From hydra-os/)
// The paths of the grammar: a change in them has the parser's checks run (the report tier)
const GRAMMAR = [/^games\/dq0\/commands\./, /^games\/dq0c\//, /^games\/dq0\/tools\/(command\w*\.js|cmdmatch\/)/, /^games\/dq0\/resolve\.c$/];

// The parser's checks: the matcher on sim65 (its default), what each line means (--mean), the grammar and corpus
const parser = node => [
  { what: 'the parser: commandmatch-test.js', cmd: node(TOOLS + 'commandmatch-test.js') },
  { what: 'the parser: commandmatch-test.js --mean', cmd: node(TOOLS + 'commandmatch-test.js', '--mean') },
  { what: 'the parser: commandcorpus.js', cmd: node(TOOLS + 'commandcorpus.js') },
];

// Has the grammar changed since ref?  OUT: [the paths] (null: not known: say so, run)
function grammarChanged(ref) {
  try { return require('../../../base/sim/select.js').changedFiles(TOP, ref).files.filter(f => GRAMMAR.some(re => re.test(f))); } catch (e) { return null; }
}

function steps(tier, { ref, soak, suite, node }) {
  const PARSER = parser(node);
  if (tier === 'report') {
    const g = grammarChanged(ref);
    return [
      suite('RULES=null: the meaning tests of them', { RULES: 'null' }, ['--changed=' + ref]),
      ...(g === null || g.length ? PARSER.map(s => Object.assign({}, s, { what: s.what + (g ? ' (' + g.length + ' grammar file(s) changed)' : ' (the grammar\'s changes not known)') }))
        : [{ what: 'the parser\'s: skipped, no grammar file changed since ' + ref, skip: true }]),
    ];
  }
  return [
    suite('the game on the Vera X, its keyboard and mouse, on each board (SCREEN=1)', { SCREEN: '1' }, ['--board', 'both']),
    suite('RULES=null: the meaning tests', { RULES: 'null' }, []),
    { what: 'the soak: 200 seeds', env: { RULES: '' }, cmd: node(TOOLS + 'soak.js', '-n', '200', ...soak) },
    { what: 'the soak: 60 seeds, fights (-fight 0.8)', env: { RULES: '' }, cmd: node(TOOLS + 'soak.js', '-n', '60', '-fight', '0.8', ...soak) },
    { what: 'the soak: 20 lives, three dungeons each, each played twice (-life 3 -same)', env: { RULES: '' }, cmd: node(TOOLS + 'soak.js', '-n', '20', '-life', '3', '-same', ...soak) },
    suite('dq0answer at DQ0ANS_WAIT=1', { DQ0ANS_WAIT: '1' }, ['dq0answer']),
    suite('dq0answer at DQ0ANS_WAIT=2', { DQ0ANS_WAIT: '2' }, ['dq0answer']),
    ...PARSER,
  ];
}

module.exports = { env: { RULES: '', DQ0ANS_WAIT: '0' }, what: tier => tier === 'lead' ? ' (dq0answer at DQ0ANS_WAIT=0)' : '', steps };
