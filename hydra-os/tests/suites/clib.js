// ****************************************************************************
// clib.js - the C library's tests.  (../tests.js takes them in after its own; what an entry has is told there)
'use strict';
const fs = require('fs');
const path = require('path');

// t_clib (tests/ram: the library at its edges), copied to /ram first, then each of lines typed at rc: [the line, what's
// under it (null: nothing), and keys typed after it (else none)]
const COPY = 'cp /pc/t_clib.hyx /ram/t_clib; cd /ram; echo copied';
const at = lines => ({
  init: 't_rc',
  pc: { files: { 't_clib.hyx': () => fs.readFileSync(path.join(__dirname, '..', '..', 'obj', 'tests', 't_clib.hyx')) } },
  machine: { input: [[COPY], ...lines].map(l => '\u0101' + l[0] + '\r' + (l[2] || '')).join('') },
  expect: lines.map(l => '% ' + l[0] + '\n' + (l[1] === null ? '' : l[1] + '\n') + '%')
});

module.exports = {
  tests: [
    {
      name: 'cargs', what: 'a C program\'s arguments, all that a command line can bring: 79 of them; sort and grep given a folder of 40 files (they read 30 and 29)',
      cycles: 400e6,
      ...at([
        ['./t_clib args', 'argc 2, the last args, NULL 1'],
        ['x=(a b c d e f g h i j k l m n o p q r s t u v w x y z); ./t_clib args $x $x $x', 'argc 80, the last z, NULL 1'],
        ['mkdir m; cd m; for(a in 0 1 2 3) for(b in 0 1 2 3 4 5 6 7 8 9) echo x >$a$b', null],
        ['cat * | wc -l; sort * | wc -l; grep x * | wc -l', '     40\n     40\n     40'],
      ])
    },
    {
      name: 'cfiles', what: 'the C library\'s files at their edges: open\'s O_EXCL leaves a file that\'s there alone (O_TRUNC emptied it), rename refuses another directory (it renamed in the old one), what\'s appended goes at the end after a seek and from two writers, fopen with the table full leaves main\'s variables alone, a FILE whose close fails is closed all the same; what atexit\'s functions print, and main before them, however many there are',
      cycles: 300e6,
      ...at([
        ['./t_clib files | grep -v \'^ok\'', 'files: 0 failed'],
        ['./t_clib close z', 'write 10, close 0, errno 0, closed 1\nfputs 0, fclose 0, errno 0, closed 1'],
        ['./t_clib bye 2 >o; cat o', 'main, 0 refused\nbye\nbye'],
        ['./t_clib bye 6 >o; cat o', 'main, 1 refused\nbye\nbye\nbye\nbye\nbye'],
        ['./t_clib bye 1', 'main, 0 refused\nbye'],
      ])
    },
    {
      name: 'csignal', what: 'a C program goes on after a signal it catches: a handler that makes calls of its own leaves main\'s calls, errno and _oserror alone (400 signals); what\'s printed as signals come is all there; standard input is read on after Ctrl-C (the read it stopped: -1 and EINTR, no error kept); system waits for its command to the end',
      cycles: 500e6,
      ...at([
        ['./t_clib note', 'note: 0 wrong'],
        ['./t_clib out', Array.from({ length: 100 }, (_, i) => (i + 1) + ' a line of the output').join('\n') + '\nout: ferror 0, notes 1'],
        ['./t_clib sys', 'sys: 3, notes 1'],
        ['./t_clib in', 'one\n[111]ready\n-1, EINTR 1, ferror 0, feof 0\ntwo\ntwo\n', '\u0100one\r\u0100\u0100\x03\u0100two\r'],
      ])
    },
  ],
};
