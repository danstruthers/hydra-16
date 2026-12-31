// The tests of setup (programs/setup, docs/design/plans/SETUP.md): the settings changed, kept on a card, there after a
// second boot; the menu's keys; the settings that ask; the card pulled out
'use strict';
const fs = require('fs');
const hydrafs = require('../../../base/tools/hydrafs.js');
const { shellCard } = require('../lib/common.js');

const P = '\u0100', L = l => '\u0101' + l + '\r';
const rc = '/bin/rc -l';
const kept = card => {                                      // The card's lib/settings and lib/shell now (null: not there)
  card.save();
  const v = new hydrafs.Volume(card.file, { readOnly: true }), get = n => { const e = v.tryWalk(n); return e ? v.read(e).toString('latin1') : null; };
  const r = { settings: get('lib/settings'), shell: get('lib/shell'), left: get('lib/settings.new') };
  v.close();
  return r;
};
const HEAD = '# The Hydra\'s settings: setup writes this, and init runs it at each boot.\n';
const LINE = (v, f) => 'echo ' + v + " >[2]/dev/null >'" + f + "'\n";
const with_ = (name, text) => {                             // A card with these settings
  const c = shellCard(rc, name), v = new hydrafs.Volume(c[0].file);
  v.put('lib/settings', Buffer.from(text));
  v.close();
  return [require('../lib/common.js').imageCard(0, c[0].file, 16384)];
};
// (A second boot runs with IRQs off: a boot's, not a driver's)
const quiet = m => { const run = m.run; m.run = (...a) => { const r = run.apply(m, a); m.iOffTop = m.iOffTop.filter(x => x[0] <= 5e5); return r; }; };
const W = P + P, UP = '\x1b[A' + P, DOWN = '\x1b[B' + P, RIGHT = '\x1b[C' + P, LEFT = '\x1b[D' + P;
const GREEN = '0100700B00A00500800C03E30604A45F58F83935C59F9CFC';

module.exports = {
  tests: [
    {
      name: 'setupline', what: 'setup NAME VALUE and setup -l: each setting made, and kept on the card; a line of the user\'s own left; one put back as the system starts: its line gone; what isn\'t a setting or a value',
      init: 'init', cycles: 400e6,
      get machine() {
        this.cards = with_('setupline', '# my own\necho hello from me\n');
        return { vera: true, sd: this.cards, input: ['setup -l', 'setup size 40x30; setup colours green; setup font pc; setup volume 50', 'setup bar off; setup output ntsc; setup shell basic',
          'setup volume 70; setup output vga; setup -l', 'setup time 2026-12-30 15:04; setup time 2027-01-02; date', 'setup volume 300; setup size 9x9; setup hat big; setup time noon', 'cat /sd/0/lib/settings', 'echo all done'].map(L).join('') };
      },
      expect: ['hello from me\n', 'time 2000-01-01 00:00:', '\nshell rc\nsize 80x60\ncolours grey\nfont latin\noutput vga\nvolume 100\nspeed 9600\nbar top\n',
        '\nshell basic\nsize 40x30\ncolours green\nfont pc\noutput vga\nvolume 70\nspeed 9600\nbar off\n', '2027-01-02 15:04:0', 'setup: volume: 0 to 200\n',
        'setup: size: not a value: 9x9\n  one of: 80x60 80x30 40x30\n', 'usage: setup [-l | NAME VALUE]\n  NAME: time shell size colours font output volume speed bar\n', 'setup: time: not a date or a time: 2026-12-30 15:04\n',
        '# my own\necho hello from me\n', 'all done\n'],
      check() {
        const k = kept(this.cards[0]), want = '# my own\necho hello from me\n' + LINE('mode 40x30', '#v/ctl') + LINE('colours ' + GREEN, '#v/ctl') +
          "cat /rom/lib/font/cp437 >[2]/dev/null >'#v/font'\n" + LINE('bar off', '#k/wctl') + LINE('bar off', '#c/wctl') + LINE('volume 70', '#a/sndctl');
        return [...(k.settings === want ? [] : ['the settings: ' + JSON.stringify(k.settings)]), ...(k.shell === '/bin/basic -l\n' ? [] : ['the shell: ' + k.shell]), ...(k.left === null ? [] : ['settings.new left'])];
      },
    },
    {
      name: 'setupboot', what: 'the settings run by init at the boot: the screen\'s, the volume, the bar; and a game\'s claim and release leaves the colours',
      init: 'init', cycles: 300e6,
      get machine() {
        return { vera: true, sd: with_('setupboot', HEAD + LINE('mode 80x30', '#v/ctl') + LINE('colours ' + GREEN, '#v/ctl') + LINE('volume 40', '#a/sndctl') + LINE('nonsense', '#v/ctl') + LINE('x', '#z/ctl') + LINE('bar off', '#c/wctl')),
          input: [ 'setup -l', '{echo claim all >[1=3]; echo 0123456789 >/dev/vid/pal} >[3]/dev/vid/ctl; setup -l | grep col', 'echo all done'].map(L).join('') };
      },
      expect: ['\nsize 80x30\ncolours green\nfont latin\noutput vga\nvolume 40\nspeed 9600\nbar off\n', 'grep col\ncolours green\n', 'all done\n'],
    },
    {
      name: 'setupsafe', what: 'S held down through the reset: the settings not run; and settings.new, cut off before it took its place, run',
      init: 'init', cycles: 200e6,
      start: quiet,
      get machine() { return { sd: with_('setupsafe', 'echo volume 40 >/dev/sndctl; echo the settings ran\n'), input: 'S' + L('setup -l') + L('mv /sd/0/lib/settings /sd/0/lib/settings.new; reboot') + P + L('setup -l') + L('echo all done') }; },
      expect: ['\nshell rc\nvolume 100\nspeed 9600\nbar top\n', 'the settings ran\n', '\nshell rc\nvolume 40\nspeed 9600\nbar top\n', 'all done\n'],
    },
    {
      name: 'setupmenu', what: 'the menu at a serial terminal, no Vera X: the time typed, a bad one refused; each setting changed by the arrows; kept by s, put back by q',
      init: 'init', cycles: 600e6,
      get machine() {
        this.cards = shellCard(rc, 'setupmenu');
        return { sd: this.cards, input: L('setup') + W + '\r' + P + 'noon\r' + W + '\r' + P + '2026-12-30 15:04\r' + W + DOWN + RIGHT + DOWN + RIGHT + RIGHT + LEFT + DOWN + RIGHT + DOWN + RIGHT + RIGHT + W + 's' + L('setup -l') +
          L('setup') + W + UP + LEFT + UP + UP + LEFT + LEFT + 'q' + L('setup -l | tail -3') + L('cat /lib/shell') + L('echo all done') };
      },
      expect: [' Hydra setup', '> Date and time   2000-01-01', '  Shell           rc', '  Volume          100', '  Serial speed    9600', '  Bar             Top', 'S: keep, and leave   Q: put them back',
        "That isn't a date or a time", '> Shell           HyForth', '> Volume          110', '> Volume          120', '> Volume          110', '> Serial speed    19200?  Enter: try', '> Bar             Bottom', '> Bar             Off',
        '% setup -l\ntime 2026-12-30 15:04:', '\nshell forth\nvolume 110\nspeed 9600\nbar off\n', '> Bar             Bottom', '> Volume          100', '> Volume          90', '% setup -l | tail -3\nvolume 110\nspeed 9600\nbar off\n', '/bin/forth -l\n', 'all done\n'],
      check() {
        const k = kept(this.cards[0]);
        return k.settings === HEAD + LINE('volume 110', '#a/sndctl') + LINE('bar off', '#k/wctl') + LINE('bar off', '#c/wctl') ? [] : ['the settings: ' + JSON.stringify(k.settings)];
      },
    },
    {
      name: 'setupspeed', what: 'the serial speed at a serial terminal: tried, and back with no y in 30 seconds; with one, kept, and made at the next boot',
      init: 'init', cycles: 900e6, start: quiet,
      get machine() {
        return { sd: shellCard(rc, 'setupspeed'), input: L('setup') + W + DOWN + DOWN + DOWN + RIGHT + '\r' + P.repeat(75) + 'q' + L('cat /dev/serctl | head -1') +
          L('setup') + W + DOWN + DOWN + DOWN + RIGHT + '\r' + P.repeat(8) + 'y' + W + 's' + L('cat /dev/serctl | head -1; reboot') + P + L('cat /dev/serctl | head -1; echo again') + L('echo all done') };
      },
      expect: ['The port goes to 19200 now.', 'Can you read this?  Press Y.', '> Serial speed    9600', 'head -1\nb9600\n', 'Can you read this?  Press Y.', '> Serial speed    19200', 'reboot\nb19200\n', 'echo again\nb19200\nagain\n', 'all done\n'],
    },
    {
      name: 'setupscreen', what: 'the menu at the Vera X\'s screen, by its keyboard, in each size; the screen\'s output tried: back with no y; and the colours put back by q',
      init: 'init', cycles: 1100e6,
      get machine() {
        const K = t => '\u0102' + t + '\u0103' + W, N = '\r', see = N + L("cat '#k/text'");
        return { vera: true, smc: true, sd: shellCard(rc, 'setupscreen'), input: P.repeat(12) + '\r' + W + K('setup\r') + W + see + W + K('j') + K('j') + K('l') + W + see + W + K('l') + W + see + W + K('j') + K('l') + K('j') + K('j') + K('l') + K('\r') +
          W + see + L('grep output /dev/vid/ctl') + P.repeat(75) + N + L('grep output /dev/vid/ctl') + L('setup -l | grep col') + W + W + W + K('q') + W + N + L('setup -l | tail -7') + L('echo all done') };
      },
      expect: ['> Date and time', '> Text size       80 x 30', '  Bar             Top', '> Text size       40 x 30', '  Bar             Top', 'Q: put them back', 'Can you read this?  Press Y.', 'output ntsc\n', 'output vga\n', 'colours green\n',
        'size 80x60\ncolours grey\nfont latin\noutput vga\nvolume 100\nspeed 9600\nbar top\n', 'all done\n'],
    },
    {
      name: 'setupcut', what: 'the power cut after each block written as setup keeps a setting: the old settings or the new, in settings or (as init looks) settings.new',
      init: 'init', cycles: 300e6,
      get machine() {
        const [c] = with_('setupcut', HEAD + LINE('volume 40', '#a/sndctl')), write = c.write;
        this.was = fs.readFileSync(c.file); this.log = [];
        c.write = (n, b) => { this.log.push([n, Buffer.from(b)]); write(n, b); };
        return { sd: [c], input: L('setup volume 70') + L('setup bar off') + L('echo all done') };
      },
      expect: ['all done\n'],
      check() {
        const want = [LINE('volume 40', '#a/sndctl'), LINE('volume 70', '#a/sndctl'), LINE('volume 70', '#a/sndctl') + LINE('bar off', '#k/wctl') + LINE('bar off', '#c/wctl')].map(x => HEAD + x);
        const img = Buffer.from(this.was), f = [], card = { read: n => img.subarray(n * 512, n * 512 + 512), write() {} };
        this.log.forEach(([n, b], i) => {
          b.copy(img, n * 512);
          const v = new hydrafs.Volume(card, { readOnly: true }), e = v.tryWalk('lib/settings') || v.tryWalk('lib/settings.new');
          const t = e && v.read(e).toString('latin1');
          if (!want.includes(t)) f.push('cut after block ' + (i + 1) + ' of ' + this.log.length + ': ' + JSON.stringify(t && t.slice(-60)));
          if (i === this.log.length - 1 && t !== want[2]) f.push('at the end: ' + JSON.stringify(t));
        });
        if (this.log.length < 8) f.push('only ' + this.log.length + ' blocks written');
        return f.slice(0, 8);
      },
    },
  ],
};
