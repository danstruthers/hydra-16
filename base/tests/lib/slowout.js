// ****************************************************************************
// slowout.js - a program's standard output made slow, as a pipe's is on Linux when it's full: each write waits a
// moment, those after it queued in Node until it's done.  A program that ends with process.exit loses them.  Loaded
// before the program (node --require): the runout test's (tests/tests.js), for the test runner's own end.
'use strict';
const out = process.stdout, write = out._write;
out._writev = null;                                           // (What's queued, a write at a time too)
out._write = (chunk, encoding, done) => { setTimeout(() => write.call(out, chunk, encoding, done), 20); };
