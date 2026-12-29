// ****************************************************************************
// danlang.js - danlang's program, for the checks that run it (numxcheck.js, hyxcheck.js, ../idml/make.js):
//   program(given)   the file given, else $DANLANG's, else the newest build of the danlang folder beside this repository (from
//                    a worktree of it, beside the main checkout)
//   newest(tree)     a danlang folder's newest build: bin/Release's or bin/Debug's, for whichever .NET (net8.0 ...)
// A folder with no build, or none since its source last changed, ends the check with what to do about it: an old build's answers
// are its own time's, and every difference found is a false one (numxcheck.js's 4,676, 28 December 2026).  A program given is run as it is.
'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const EXE = process.platform === 'win32' ? 'danlang.exe' : 'danlang', TOP = path.join(__dirname, '..', '..', '..');
const inside = d => { try { return fs.readdirSync(d).map(n => path.join(d, n)); } catch (e) { return []; } };
const time = f => { try { return fs.statSync(f).mtimeMs; } catch (e) { return 0; } };

// When a danlang folder's C# last changed (its .cs and .csproj files, not what a build made)
const changed = d => fs.readdirSync(d, { withFileTypes: true }).reduce((t, x) => Math.max(t, x.isDirectory() ? /^(\.|bin$|obj$)/.test(x.name) ? 0 : changed(path.join(d, x.name))
  : /\.(cs|csproj)$/.test(x.name) ? time(path.join(d, x.name)) : 0), 0);
const fail = msg => { console.error(msg + ': build it (dotnet build -c Release, there), or give the check a program'); process.exit(2); };

function newest(tree) {
  const built = d => time(path.join(path.dirname(d), 'danlang.dll')) || time(d);   // (The program's code is in its .dll)
  const all = ['Release', 'Debug'].flatMap(k => inside(path.join(tree, 'bin', k))).filter(d => /^net[\d.]+$/.test(path.basename(d)))
    .map(d => path.join(d, EXE)).filter(f => time(f));
  const its = all.sort((a, b) => built(b) - built(a))[0];
  if (!its) fail('no build of danlang in ' + tree);
  if (built(its) < changed(tree)) fail('danlang\'s newest build, ' + its + ', is older than its source');
  return its;
}

function program(given) {
  if (given || process.env.DANLANG) return given || process.env.DANLANG;
  const beside = [path.resolve(TOP, '..', 'danlang')];
  try {
    const git = execFileSync('git', ['rev-parse', '--path-format=absolute', '--git-common-dir'], { cwd: TOP, encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim();
    beside.push(path.resolve(git, '..', '..', 'danlang'));
  } catch (e) { /* (No git: beside this folder alone) */ }
  const tree = beside.find(d => fs.existsSync(d));
  if (!tree) fail('no danlang folder: ' + [...new Set(beside)].join(' or '));
  return newest(tree);
}

module.exports = { program, newest };
