// hyvmxt.js (node tools/hyvmxt.js modules/hylang/vmxt.inc): writes modules/hylang/vmxt.inc, the native code's templates (vmx.inc's), from the descriptions here.
// A template's code is ca65's, with {B n} (the op's data byte n), {U n} (byte n, bit 0 clear: a fixnum's low byte,
// untagged), {T n} (the native place of the jump target in data bytes n, n + 1), {N} (the next op's entry) where an
// operand goes; @x labels are its own.  Each: .byte len, flags, patches; then (offset, kind, data byte) each; its code
const fs = require('fs');
const out = process.argv[2];
const T = [];
const tpl = (name, flags, code) => T.push({ name, flags, code });
const STUB = 'TF_STUB', NOR = 'TF_NOR';

// ---- Plain ops
tpl('const', '0', `
  lda #{B 1}
  sta ex
  lda #{B 2}
  sta ex + 1`);
const PUSHEX = `
  lda ex
  sta (sp)
  ldy #1
  lda ex + 1
  sta (sp),y
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:`;
tpl('push', '0', PUSHEX);
tpl('cpush', '0', `
  lda #{B 1}
  sta (sp)
  ldy #1
  lda #{B 2}
  sta (sp),y
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:`);
tpl('local', `${STUB} | ${NOR}`, `
  bit vm_mat
  bmi @s
  ldy #{B 1}
  lda (vm_s),y
  sta ex
  iny
  lda (vm_s),y
  sta ex + 1
  jmp {N}
@s:`);
tpl('lpush', `${STUB} | ${NOR}`, `
  bit vm_mat
  bmi @s
  ldy #{B 1}
  lda (vm_s),y
  sta (sp)
  iny
  lda (vm_s),y
  ldy #1
  sta (sp),y
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:
  jmp {N}
@s:`);
tpl('setl', STUB, `
  bit vm_mat
  bmi @s
  ldy #{B 1}
  lda ex
  sta (vm_s),y
  iny
  lda ex + 1
  sta (vm_s),y
  stz ex
  stz ex + 1
  jmp {N}
@s:`);
// JE k t: an error, its stub (k words dropped, to t); else on
tpl('je', STUB, `
  lda ex
  lsr
  bcs @n
  jsr vm_iserr
  bcs @s
@n:
  jmp {N}
@s:`);
tpl('jmp', '0', `
  jmp {T 1}`);
tpl('jf', '0', `
  lda ex + 1
  bne @no
  lda ex
  beq @to
  cmp #<SNIL
  bne @no
@to:
  jmp {T 1}
@no:`);
tpl('jt', '0', `
  lda ex + 1
  bne @to
  lda ex
  beq @no
  cmp #<SNIL
  beq @no
@to:
  jmp {T 1}
@no:`);
tpl('loop', STUB, `
  bit intr
  bmi @s
  jmp {T 1}
@s:`);
tpl('doti', '0', `
  lda sp
  sec
  sbc #4
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1
  ldy #2
  lda (ht),y
  sta ex
  cmp (ht)
  iny
  lda (ht),y
  sta ex + 1
  ldy #1
  sbc (ht),y
  bvc :+
  eor #$80
:
  bmi @in
  jmp {T 1}
@in:`);
tpl('dotinc', '0', `
  lda sp
  sec
  sbc #2
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1
  lda (ht)
  clc
  adc #2
  sta (ht)
  ldy #1
  lda (ht),y
  adc #0
  sta (ht),y`);
tpl('stt', '0', `
  lda sp
  sec
  sbc #2
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1
  lda ex
  sta (ht)
  ldy #1
  lda ex + 1
  sta (ht),y`);
// EACHI t: the next item (vm_eachn's), none left, to t
tpl('eachi', '0', `
  jsr vm_eachn
  bcc :+
  jmp {T 1}
:`);
tpl('popx', '0', `
  jsr pop
  sta ex
  stx ex + 1`);
tpl('drop', '0', `
  lda #{B 1}
  jsr drop
  stz ex
  stz ex + 1`);

// ---- The fused ops: their tests (true: ex = T, on; false: ex = NIL, to the target), their arithmetic (ex; LQP and
// LL's bit 0: pushed)
const TRUEFALSE = (t) => `
  lda #<T_VAL
  sta ex
  stz ex + 1
  jmp {N}
@f:
  stz ex
  stz ex + 1
  jmp {T ${t}}
@s:`;
// A local's value (data byte 2) or ex, a fixnum (bit 0: else the stub), its low byte in .A (.Y the local's place);
// its high byte (HI) after
const LOADL = `
  bit vm_mat
  bmi @s
  ldy #{B 2}
  lda (vm_s),y
  bit #1
  beq @s`;
const LOADX = `
  lda ex
  bit #1
  beq @s`;
const HI = { l: `
  iny
  lda (vm_s),y`, x: `
  lda ex + 1` };
// The value (l: the local, x: ex) against the constant at data bytes c, c + 1: =; or N = 1 if it's < c (lt), or c <
// it (gt: the local to ht first)
const TESTC = (v, c, t, kind) => {
  const load = v === 'l' ? LOADL : LOADX;
  if (kind === 'zerop' || kind === 'onep' || kind === 'eqc') {
    const lo = kind === 'zerop' ? '<FIX(0)' : kind === 'onep' ? '<FIX(1)' : `{B ${c}}`;
    const hi = kind === 'zerop' || kind === 'onep' ? '0' : `{B ${c + 1}}`;
    return load + `
  cmp #${lo}
  bne @f` + HI[v] + `
  cmp #${hi}
  bne @f` + TRUEFALSE(t);
  }
  const m = { ltc: ['lt', 'bpl'], gec: ['lt', 'bmi'], gtc: ['gt', 'bpl'], lec: ['gt', 'bmi'] }[kind];
  const w = v === 'l' ? 'ht' : 'ex';
  return load + (m[0] === 'lt' ? `
  cmp #{B ${c}}` + HI[v] + `
  sbc #{B ${c + 1}}` : (v === 'l' ? `
  sta ht` + HI[v] + `
  sta ht + 1` : '') + `
  lda #{B ${c}}
  cmp ${w}
  lda #{B ${c + 1}}
  sbc ${w} + 1`) + `
  bvc :+
  eor #$80
:
  ${m[1]} @f` + TRUEFALSE(t);
};
for (const k of ['zerop', 'onep', 'ltc', 'gtc', 'lec', 'gec', 'eqc']) {
  tpl('jlq_' + k, STUB, TESTC('l', 3, 5, k));
  tpl('jq_' + k, STUB, TESTC('x', 2, 4, k));
}
// LQ's (and LQP's) arithmetic: ex = the local + or - the constant (data 3, 4), 1+, 1- (its tag kept); LQP's pushed
// from .A, its high byte
const ARITH = {
  addc: ['clc', 'adc #{U 3}', 'adc #{B 4}'],
  subc: ['sec', 'sbc #{U 3}', 'sbc #{B 4}'],
  inc: ['clc', 'adc #2', 'adc #0'],
  dec: ['sec', 'sbc #2', 'sbc #0'],
};
for (const k of Object.keys(ARITH)) {
  const [c, lo, hi] = ARITH[k];
  const body = LOADL + `
  ${c}
  ${lo}
  sta ex` + HI.l + `
  ${hi}
  bvs @s
  sta ex + 1`;
  tpl('lq_' + k, STUB, body + `
  jmp {N}
@s:`);
  tpl('lqp_' + k, STUB, body + `
  ldy #1
  sta (sp),y
  lda ex
  sta (sp)
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:
  jmp {N}
@s:`);
}
// LL's: the two locals (data 2, 3), fixnums: the first to ht, the second where it is (.Y its low byte's place)
const LOAD2 = `
  bit vm_mat
  bmi @s
  ldy #{B 2}
  lda (vm_s),y
  sta ht
  iny
  lda (vm_s),y
  sta ht + 1
  ldy #{B 3}
  lda (vm_s),y
  and ht
  lsr
  bcc @s`;
const LLA = {
  add: `
  lda (vm_s),y
  and #$FE
  clc
  adc ht
  sta ex
  iny
  lda (vm_s),y
  adc ht + 1
  bvs @s
  sta ex + 1`,
  sub: `
  lda ht
  sec
  sbc (vm_s),y
  ora #1
  sta ex
  iny
  lda ht + 1
  sbc (vm_s),y
  bvs @s
  sta ex + 1`,
};
for (const k of Object.keys(LLA)) {
  tpl('ll_' + k, STUB, LOAD2 + LLA[k] + `
  jmp {N}
@s:`);
  tpl('llp_' + k, STUB, LOAD2 + LLA[k] + PUSHEX + `
  jmp {N}
@s:`);
}
// JLL's: ht against the second, where it is
const CMPV = (kind) => kind === 'lt' ? `
  lda ht
  cmp (vm_s),y
  iny
  lda ht + 1
  sbc (vm_s),y
  bvc :+
  eor #$80
:` : `
  lda (vm_s),y
  cmp ht
  iny
  lda (vm_s),y
  sbc ht + 1
  bvc :+
  eor #$80
:`;
for (const [k, m] of Object.entries({ lt: ['lt', 'bpl'], ge: ['lt', 'bmi'], gt: ['gt', 'bpl'], le: ['gt', 'bmi'] }))
  tpl('jll_' + k, STUB, LOAD2 + CMPV(m[0]) + `
  ${m[1]} @f` + TRUEFALSE(4));
tpl('jll_eq', STUB, LOAD2 + `
  lda ht
  cmp (vm_s),y
  bne @f
  iny
  lda ht + 1
  cmp (vm_s),y
  bne @f` + TRUEFALSE(4));

// ---- Calls: {D k} the address of the op's data byte k (in its stub), {M k} 2 * data byte k + 2 (the frame's record
// place for k arguments), {C} the function's start, {RL}, {RH} the return place (a fixnum) of the next op's entry
const PUSHAX = `
  sta (sp)
  ldy #1
  txa
  sta (sp),y
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:`;
const DEPTH = `
  lda depth + 1
  cmp #>MAX_DEPTH
  bcc @ok
  bne @s
  lda depth
  cmp #<MAX_DEPTH
  bcs @s
@ok:`;
// A frame's record pushed (its return, no scope), vm_s its function's word (ht); near a page's end, vm_rec's (VPUSH's
// way: vm_page may spill and move the stack down, vm_s from sp then).  @sx: the stub, for a branch from far before
const RECORD = `
  lda sp
  cmp #$FC
  bcs @r2
  lda #{RL}
  sta (sp)
  ldy #1
  lda #{RH}
  sta (sp),y
  iny
  lda #0
  sta (sp),y
  iny
  sta (sp),y
  lda sp
  adc #4
  sta sp
  lda ht
  sta vm_s
  lda ht + 1
  sta vm_s + 1
  bra @r4
@sx:
  jmp {S}
@r2:
  lda #{RL}
  ldx #{RH}
  ldy #{M 1}
  jsr vm_rec
@r4:`;
// SHEAD m c t sym ep v: its cache (the global's value at epoch ep), pushed while it's this epoch and no scope's made
tpl('shead', STUB, `
  bit vm_mat
  bmi @s
  lda {D 8}
  cmp vm_ep
  bne @s
  lda {D 9}
  cmp vm_ep + 1
  bne @s
  lda {D 10}
  ldx {D 11}` + PUSHAX + `
  jmp {N}
@s:`);
// HEAD 1 c t (vx_tpl's, one argument alone): a buffer (given its index) or a function partially applied, pushed
tpl('head', STUB, `
  lda ex
  lsr
  bcs @s
  ldx ex + 1
  cpx #IMM_PAGES
  bcc @s
  lda pk,x
  cmp #PK_BUFFER
  beq @p
  cmp #PK_PARTIAL
  bne @s
@p:` + PUSHEX + `
  jmp {N}
@s:`);
// BCALL b k h r (vx_tsel's, by b and k: BCB below): the built-in's quick way, a routine of the machine's (vm_bmul:
// * of two fixnums whose product is one; vm_band, vm_bor, vm_bxor, vm_bshl, vm_bshr of two fixnums; vm_bchat: char-at
// of a string and an index in it; vm_bccode: char-code of a character): ex its value, the arguments dropped; else
// BCALL's way, its stub
const BCB = [['bmul', 'BIN_MUL', 2, 'vm_bmul'], ['band', 'BIN_BITAND', 2, 'vm_band'], ['bor', 'BIN_BITOR', 2, 'vm_bor'],
  ['bxor', 'BIN_BITXOR', 2, 'vm_bxor'], ['bshl', 'BIN_SHL', 2, 'vm_bshl'], ['bshr', 'BIN_SHR', 2, 'vm_bshr'],
  ['bchat', 'BIN_CHARAT', 2, 'vm_bchat'], ['bccode', 'BIN_CHARCODE', 1, 'vm_bccode']];
for (const [n, , , r] of BCB) tpl(n, STUB, `
  jsr ${r}
  bcs @s
  jmp {N}
@s:`);
// CALL m ret fn ep code bank idx h r: the function it called last (its cache), at this epoch, under the arguments:
// its frame (the return, no scope) and its code (in this bank: at once; another, through vm_next); missed, its stub
// to op_callm (TF_MISS: a buffer's byte, else the call's way)
tpl('call', `${STUB} | TF_MISS`, `
  lda {D 6}
  cmp vm_ep
  bne @sx
  lda {D 7}
  cmp vm_ep + 1
  bne @sx
  lda sp
  sec
  sbc #{M 1}
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1
  lda (ht)
  cmp {D 4}
  bne @sx
  ldy #1
  lda (ht),y
  cmp {D 5}
  bne @sx
  bit intr
  bmi @sx
  bvs @sx` + DEPTH + RECORD + `
  lda #{M 1}
  sta vm_rb
  stz vm_mat
  inc depth
  bne :+
  inc depth + 1
:
  lda {D 11}
  cmp vm_idx
  bne @far
  jmp ({D 8})
@far:
  sta vm_idx
  lda {D 10}
  sta vm_bank
  lda {D 8}
  sta vm_ip
  lda {D 9}
  sta vm_ip + 1
  jmp vm_next
@s:`);
// The check of CSELF and TSELF (SELFQ's): this frame's function under the arguments, no Ctrl-C nor a note; ht its
// place.  (As many arguments as the formals, vm_rb M: vc_self's, which makes CSELF and TSELF only of so many)
const SELF = `
  lda sp
  sec
  sbc #{M 1}
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1
  ldy #1
  lda (ht),y
  cmp (vm_s),y
  bne @s
  lda (ht)
  cmp (vm_s)
  bne @s
  bit intr
  bmi @s
  bvs @s`;
// CSELF m code ret h r: its frame (the return, no scope), its code from its start
tpl('cself', STUB, SELF + DEPTH + RECORD + `
  stz vm_mat
  inc depth
  bne :+
  inc depth + 1
:
  jmp {C}
@s:`);
// TSELF m code 0: the arguments to this frame's (in line for 0 to 4: tself0 ..., vx_tpl's choice), its record's scope
// none again if one was made, the stack cut back to the record's end, its code from its start
// tselfh (h): past a flagged SHEAD (vx_tsel's): its head not pushed (shself), unless vm_shf says the machine's way
// pushed it (TSELF's way then, the stub); Ctrl-C or a note, the head pushed first (vm_tsh), then the stub; ht a word
// under the arguments, as SELF's
const TSH = `
  bit vm_shf
  bmi @s
  bit intr
  bmi @h
  bvs @h
  lda sp
  sec
  sbc #{M 1}
  sta ht
  lda sp + 1
  sbc #0
  sta ht + 1`;
const TSELF = (m, h) => (h ? TSH : SELF) + (m === null ? `
  ldx #{B 1}
  beq @args
  ldy #2
@arg:
  lda (ht),y
  sta (vm_s),y
  iny
  lda (ht),y
  sta (vm_s),y
  iny
  dex
  bne @arg
@args:` : m === 0 ? '' : `
  ldy #2` + [...Array(m)].map((_, i) => `
  lda (ht),y
  sta (vm_s),y
  iny
  lda (ht),y
  sta (vm_s),y` + (i < m - 1 ? `
  iny` : '')).join('')) + `
  bit vm_mat
  bpl @kept
  ldy #{M 1}
  iny
  iny
  lda #0
  sta (vm_s),y
  iny
  sta (vm_s),y
  stz vm_mat
@kept:
  lda #{M 1}
  clc
  adc #4
  adc vm_s
  sta sp
  lda vm_s + 1
  adc #0
  sta sp + 1
  cmp stk_basep
  bne @go
  lda spilled
  beq @go
  jsr unspill
@go:
  jmp {C}` + (h ? `
@h:
  lda #{B 1}
  jsr vm_tsh
  jmp {S}` : '') + `
@s:`;
tpl('tself', STUB, TSELF(null));
for (let m = 0; m <= 4; m++) tpl('tself' + m, STUB, TSELF(m));
tpl('tselfh', STUB, TSELF(null, 1));
for (let m = 0; m <= 4; m++) tpl('tselfh' + m, STUB, TSELF(m, 1));
// SHEAD m|$80 ... (flagged: a tail call of the function by its own name, its arguments calling nothing): its cache
// holds this frame's function alone (op_shead's), so at its epoch, no scope made, nothing's pushed (vm_shf 0: the
// TSELF after it, tselfh, takes its arguments so); else the machine's way (pushed, vm_shf $80)
tpl('shself', STUB, `
  bit vm_mat
  bmi @s
  lda {D 8}
  cmp vm_ep
  bne @s
  lda {D 9}
  cmp vm_ep + 1
  bne @s
  stz vm_shf
  jmp {N}
@s:`);
// RET: vm_nret's, in ROM (it patches nothing, and a function has two or three: three bytes each, not a hundred)
tpl('ret', '0', `
  jmp vm_nret`);
// A return pad (vx_padt's: past CALL's and CSELF's data, where their returns go, and their code in the machine goes
// on; HEAD's and SHEAD's t, VXK_Q): the caller's frame from the call's h and r, as the machine's RET finds it (vm_s
// h words below the stack's top, vm_rb, vm_mat from its record's scope).  Whichever way it's come to, the stack's
// top is where the call's function was, and the frame what the machine found already, if it did: the same again.
// (Its error's check: RET's, the machine's, the evaluator's resume's)
const PAD = (h, r) => `
  lda #{W ${h}}
  ldy #{U ${r}}
  jsr vm_pad`;
tpl('pcall', '0', PAD(12, 13));
tpl('pself', '0', PAD(6, 7));

// ---- Locals and blocks: {DL}, {DH} the place (a fixnum) of the op's data (LOCALS': the record's scope word)
// LOCALS kt kn tbl names: the record's scope word its place; the scope's slot NIL, then kt holes pushed
tpl('locals', STUB, `
  ldy vm_rb
  iny
  iny
  lda #{DL}
  sta (vm_s),y
  iny
  lda #{DH}
  sta (vm_s),y
  lda #0
  tax` + PUSHAX + `
  ldx #{B 1}
@h:
  lda #<UNBOUND
  sta (sp)
  ldy #1
  lda #>UNBOUND
  sta (sp),y
  lda sp
  clc
  adc #2
  sta sp
  bne :+
  jsr vm_page
:
  dex
  bne @h
  jmp {N}
@s:`);
// BLOCK fb k vb parent names: its frame slot NIL, its k variables holes (its data after it: the blocks' table's)
tpl('block', STUB, `
  ldy #{B 1}
  lda #0
  sta (vm_s),y
  iny
  sta (vm_s),y
  ldx #{B 2}
  beq @d
  ldy #{B 3}
@h:
  lda #<UNBOUND
  sta (vm_s),y
  iny
  lda #>UNBOUND
  sta (vm_s),y
  iny
  dex
  bne @h
@d:
  jmp {N}
@s:`);
// A block's variable (LOCALB y fb p sym, SETLB y fb p, SETBLB y fb p sym), in its slot while the block has no scope
const NOSCOPE = `
  ldy #{B 2}
  iny
  lda (vm_s),y
  cmp #IMM_PAGES
  bcs @s`;
const HOLE = (yb) => `
  ldy #{B ${yb}}
  iny
  lda (vm_s),y
  bne @set
  dey
  lda (vm_s),y
  cmp #<UNBOUND
  beq @s
@set:`;
const STOREY = (yb) => `
  ldy #{B ${yb}}
  lda ex
  sta (vm_s),y
  iny
  lda ex + 1
  sta (vm_s),y
  stz ex
  stz ex + 1
  jmp {N}
@s:`;
const LOADHOLE = (yb) => `
  ldy #{B ${yb}}
  lda (vm_s),y
  sta ex
  iny
  lda (vm_s),y
  sta ex + 1
  bne @ok
  lda ex
  cmp #<UNBOUND
  beq @s
@ok:
  jmp {N}
@s:`;
tpl('localb', STUB, NOSCOPE + LOADHOLE(1));
tpl('setlb', STUB, NOSCOPE + STOREY(1));
tpl('setblb', STUB, NOSCOPE + HOLE(1) + STOREY(1));
// A local (LOCALH y sym, SETBL y sym), in its slot while no scope's made
tpl('localh', STUB, `
  bit vm_mat
  bmi @s` + LOADHOLE(1));
tpl('setbl', STUB, `
  bit vm_mat
  bmi @s` + HOLE(1) + STOREY(1));
// TRYE t: ex not an error, to t
tpl('trye', '0', `
  jsr vm_iserr
  bcs @on
  jmp {T 1}
@on:`);
// The quick ops of two values (ADD ... NEQ): the first popped (not past the stack's page), fixnums
const POP2 = `
  lda sp
  beq @s
  sec
  sbc #2
  sta sp
  lda (sp)
  sta ht
  and ex
  lsr
  bcc @u
  ldy #1
  lda (sp),y
  sta ht + 1`;
const UNPOP = `
@u:
  lda sp
  clc
  adc #2
  sta sp
@s:`;
tpl('add', STUB, POP2 + `
  lda ex
  and #$FE
  clc
  adc ht
  tax
  lda ex + 1
  adc ht + 1
  bvs @u
  sta ex + 1
  stx ex
  jmp {N}` + UNPOP);
tpl('sub', STUB, POP2 + `
  lda ex
  and #$FE
  sta hn
  lda ht
  sec
  sbc hn
  tax
  lda ht + 1
  sbc ex + 1
  bvs @u
  sta ex + 1
  stx ex
  jmp {N}` + UNPOP);
const CMP2 = (k) => k === 'eq' ? `
  lda ht
  cmp ex
  bne @f
  lda ht + 1
  cmp ex + 1
  bne @f` : (k === 'lt' || k === 'ge' ? `
  lda ht
  cmp ex
  lda ht + 1
  sbc ex + 1` : `
  lda ex
  cmp ht
  lda ex + 1
  sbc ht + 1`) + `
  bvc :+
  eor #$80
:
  ${k === 'lt' || k === 'gt' ? 'bpl' : 'bmi'} @f`;
for (const k of ['lt', 'gt', 'le', 'ge', 'eq'])
  tpl('q_' + k, STUB, POP2 + CMP2(k) + `
  lda #<T_VAL
  sta ex
  stz ex + 1
  jmp {N}
@f:
  stz ex
  stz ex + 1
  jmp {N}` + UNPOP);

// GETB, PUTB (EXT's: x e t sym ep base bank size h r): a global buffer's byte, its place in the op's cache at this epoch;
// ANDC ... (x e t c h r).  Past the JE after them, to t
const CACHED = `
  bit vm_mat
  bmi @s
  lda {D 7}
  cmp vm_ep
  bne @s
  lda {D 8}
  cmp vm_ep + 1
  bne @s`;
tpl('getb', STUB, CACHED + `
  lda ex + 1
  lsr
  tax
  lda ex
  ror
  bcc @s
  sta ht
  cmp {D 12}
  txa
  sbc {D 13}
  bcs @s
  lda ht
  adc {D 9}
  sta ht
  txa
  adc {D 10}
  sta ht + 1
  lda {D 11}
  jsr vm_bfetch
  jmp {T 3}
@s:`);
tpl('putb', STUB, CACHED + `
  lda ex + 1
  lsr
  bne @s
  lda ex
  ror
  bcc @s
  sta hn
  lda sp
  beq @s
  sec
  sbc #2
  sta ht
  lda sp + 1
  sta ht + 1
  ldy #1
  lda (ht),y
  lsr
  tax
  lda (ht)
  ror
  bcc @s
  tay
  cmp {D 12}
  txa
  sbc {D 13}
  bcs @s
  lda ht
  sta sp
  tya
  adc {D 9}
  sta ht
  txa
  adc {D 10}
  sta ht + 1
  lda {D 11}
  jsr vm_bstore
  jmp {T 3}
@s:`);
for (const k of ['and', 'ora']) tpl(k + 'c', STUB, `
  lda ex
  bit #1
  beq @s
  ${k} #{B 5}
  sta ex
  lda ex + 1
  ${k} #{B 6}
  sta ex + 1
  jmp {T 3}
@s:`);
for (const k of ['shlc', 'shrc']) tpl(k, STUB, `
  ldx #{B 5}
  jsr vm_${k}
  bcs @s
  jmp {T 3}
@s:`);

// ---- The source
const lines = ['; ****************************************************************************',
  '; vmxt.inc - the native code\'s templates (vmx.inc\'s), made by tools/hyvmxt.js: each its length, its flags (TF_STUB: its',
  '; op\'s stub after it, its slow way; TF_NOR: not for an op with VM_R), its patches (each its offset, its kind: TPK_B',
  '; a data byte, TPK_U one untagged, TPK_T a target\'s native place, TPK_N the next op\'s; and the data byte), its code.',
  '; (Copied into RAM and run there with the VM\'s bank in place, so their calls are its: bankcheck: copied)', ''];
const kinds = { W: 'TPK_W', B: 'TPK_B', U: 'TPK_U', T: 'TPK_T', N: 'TPK_N', D: 'TPK_D', M: 'TPK_M', C: 'TPK_C', RL: 'TPK_RL', RH: 'TPK_RH', S: 'TPK_S', DL: 'TPK_DL', DH: 'TPK_DH' };
// The long templates (their stub out of a branch's reach): each branch to @s an inverted one past a jmp {S}
const FAR = new Set([]);
const INV = { bne: 'beq', beq: 'bne', bcc: 'bcs', bcs: 'bcc', bmi: 'bpl', bpl: 'bmi', bvc: 'bvs', bvs: 'bvc' };
for (const t of T) {
  const n = 'vxt_' + t.name;
  const patches = [], code = [];
  let pi = 0;
  let src = t.code.split('\n');
  if (FAR.has(t.name)) src = src.flatMap(r => { const b = r.trim().match(/^(b\w\w)\s+@s$/); return b ? [INV[b[1]] + ' :+', 'jmp {S}', ':'] : [r]; });
  for (let raw of src) {
    let l = raw.trim();
    if (!l) continue;
    l = l.replace(/@(\w+)/g, (_, x) => n + '_' + x);
    const m = l.match(/\{(RL|RH|DL|DH|[BUTNDMCSW])\s*(\d*)\}/);
    if (m) {
      const k = m[1], arg = m[2] ? +m[2] : 0, word = k === 'T' || k === 'N' || k === 'D' || k === 'C' || k === 'S';
      l = l.replace(m[0], !word ? '0' : /^jmp\b/.test(l) ? '$0000' : 'a:$0000');    // (Absolute: not $00, page zero)
      const p = n + '_p' + pi++;
      code.push(l.endsWith(':') ? l : '            ' + l.replace(/^(\w+)\s+/, (a, op) => op.padEnd(12)));
      code.push(p + ' = * - ' + (word ? 2 : 1));
      patches.push(`            .byte       ${p} - ${n}_c, ${kinds[k]}, ${arg}`);
    } else code.push(l.endsWith(':') ? l : '            ' + l.replace(/^(\w+)\s+/, (a, op) => op.padEnd(12)));
  }
  // (Its scope's check first: left out in a function that never makes one; and nothing but that in its stub's way)
  if (/^\s*bit vm_mat\s+bmi @s\s/.test(t.code)) t.flags += /^(local|lpush|setl)$/.test(t.name) ? ' | TF_MAT | TF_MATS' : ' | TF_MAT';
  lines.push(`${n}:`.padEnd(12) + `.byte       ${n}_e - ${n}_c, ${t.flags}, ${patches.length}`);
  lines.push(...patches, `${n}_c:`, ...code, `${n}_e:`, '');
  if (!/^p(call|self)$/.test(t.name)) lines.push(`.assert ${n}_e - ${n}_c + VX_STUB + 48 < 256, error, "${n}: an op's code is at most 255 bytes"`, '');
}
lines.push('; A return pad\'s length (CALL\'s and CSELF\'s the same: VXK_Q\'s)', 'VXT_PADL        = vxt_pcall_e - vxt_pcall_c',
  '.assert vxt_pself_e - vxt_pself_c = VXT_PADL, error, "the return pads are of a length"',
  '.assert vxt_call_e - vxt_call_c + 1 + VX_STUB + 14 + VXT_PADL < 256, error, "CALL\'s code is at most 255 bytes"',
  '.assert vxt_cself_e - vxt_cself_c + 1 + VX_STUB + 8 + VXT_PADL < 256, error, "CSELF\'s code is at most 255 bytes"', '');
// ---- The tables: each op's template (by its number / 2), and the fused ones' by s
const main = Array(64).fill('0');
const skip = new Set((process.env.HYVMXT_SKIP || '').split(',').filter(Boolean));   // (Templates left out: a test's)
const set = (op, t) => { if (!skip.has(t.replace('vxt_', ''))) main[op] = t; };
const OPI = { RET: 0, JE: 9, HEAD: 10, CALL: 11, SHEAD: 37, CSELF: 38, TSELF: 39, CONST: 1, LOCAL: 2, PUSH: 5, JF: 6, JT: 7, JMP: 8, LPUSH: 35, CPUSH: 36, SETL: 42, LOOP: 48, DOTI: 54, DOTINC: 55, STT: 46, POPX: 47, DROP: 58, EACHI: 57, LOCALS: 40, LOCALH: 41, SETBL: 43, BLOCK: 49, LOCALB: 50, SETLB: 51, SETBLB: 52, TRYE: 59, ADD: 17, SUB: 18, LT: 19, GT: 20, LE: 21, GE: 22, NEQ: 23 };
set(OPI.RET, 'vxt_ret'); set(OPI.JE, 'vxt_je'); set(OPI.HEAD, 'vxt_head'); set(OPI.CALL, 'vxt_call'); set(OPI.SHEAD, 'vxt_shead'); set(OPI.CSELF, 'vxt_cself'); set(OPI.TSELF, 'vxt_tself');
set(OPI.LOCALS, 'vxt_locals'); set(OPI.LOCALH, 'vxt_localh'); set(OPI.SETBL, 'vxt_setbl'); set(OPI.BLOCK, 'vxt_block'); set(OPI.LOCALB, 'vxt_localb');
set(OPI.SETLB, 'vxt_setlb'); set(OPI.SETBLB, 'vxt_setblb'); set(OPI.TRYE, 'vxt_trye'); set(OPI.ADD, 'vxt_add'); set(OPI.SUB, 'vxt_sub'); set(OPI.LT, 'vxt_q_lt');
set(OPI.GT, 'vxt_q_gt'); set(OPI.LE, 'vxt_q_le'); set(OPI.GE, 'vxt_q_ge'); set(OPI.NEQ, 'vxt_q_eq');
set(OPI.CONST, 'vxt_const'); set(OPI.LOCAL, 'vxt_local'); set(OPI.PUSH, 'vxt_push'); set(OPI.JF, 'vxt_jf'); set(OPI.JT, 'vxt_jt');
set(OPI.JMP, 'vxt_jmp'); set(OPI.LPUSH, 'vxt_lpush'); set(OPI.CPUSH, 'vxt_cpush'); set(OPI.SETL, 'vxt_setl'); set(OPI.LOOP, 'vxt_loop');
set(OPI.DOTI, 'vxt_doti'); set(OPI.DOTINC, 'vxt_dotinc'); set(OPI.STT, 'vxt_stt'); set(OPI.POPX, 'vxt_popx'); set(OPI.DROP, 'vxt_drop'); set(OPI.EACHI, 'vxt_eachi');
lines.push('; Each op\'s template (0: its stub alone; the fused ones: by s, below; TSELF\'s by its count, vx_ttself)');
for (let i = 0; i < 64; i += 8) lines.push((i ? '            ' : 'vx_tmain:   ') + '.word       ' + main.slice(i, i + 8).join(', '));
const S = ['ADD', 'SUB', 'LT', 'GT', 'LE', 'GE', 'NEQ', 'INC', 'DEC', 'ZEROP', 'ONEP', 'ADDC', 'SUBC', 'LTC', 'GTC', 'LEC', 'GEC', 'EQC'];
const fused = {
  vx_tlq: { INC: 'lq_inc', DEC: 'lq_dec', ADDC: 'lq_addc', SUBC: 'lq_subc' },
  vx_tlqp: { INC: 'lqp_inc', DEC: 'lqp_dec', ADDC: 'lqp_addc', SUBC: 'lqp_subc' },
  vx_tjlq: { ZEROP: 'jlq_zerop', ONEP: 'jlq_onep', LTC: 'jlq_ltc', GTC: 'jlq_gtc', LEC: 'jlq_lec', GEC: 'jlq_gec', EQC: 'jlq_eqc' },
  vx_tjq: { ZEROP: 'jq_zerop', ONEP: 'jq_onep', LTC: 'jq_ltc', GTC: 'jq_gtc', LEC: 'jq_lec', GEC: 'jq_gec', EQC: 'jq_eqc' },
  vx_tll: { ADD: 'll_add', SUB: 'll_sub' },
  vx_tllp: { ADD: 'llp_add', SUB: 'llp_sub' },
  vx_tjll: { LT: 'jll_lt', GT: 'jll_gt', LE: 'jll_le', GE: 'jll_ge', NEQ: 'jll_eq' },
};
lines.push('', '; The fused ops\' templates, by s (VO_ADD\'s order: (s - VO_ADD) / 2)');
for (const [tn, m] of Object.entries(fused)) {
  const row = S.map(s => m[s] ? 'vxt_' + m[s] : '0');
  lines.push(tn + ':'.padEnd(12 - tn.length) + '.word       ' + row.slice(0, 9).join(', '));
  lines.push('            .word       ' + row.slice(9).join(', '));
}
lines.push('', '; BCALL\'s of the built-ins with templates of their own (vx_tsel\'s): each one, its count, its template (0: none)',
  'VX_NBC          = ' + BCB.length, 'vx_bcb:     .byte       ' + BCB.map(b => b[1]).join(', '),
  'vx_bcn:     .byte       ' + BCB.map(b => b[2]).join(', '),
  'vx_bct:     .word       ' + BCB.map(b => skip.has(b[0]) ? '0' : 'vxt_' + b[0]).join(', '));
const noself = skip.has('shself') || skip.has('tself');
lines.push('', '; A flagged SHEAD\'s (0: none, the machine\'s way), the TSELF after it\'s (vx_tsel\'s)',
  'VXT_SHSELF      = ' + (noself ? '0' : 'vxt_shself'), 'VXT_TSELFH      = vxt_tselfh',
  'vx_ttselfh: .word       ' + [0, 1, 2, 3, 4].map(m => 'vxt_tselfh' + m).join(', '));
lines.push('', '; TSELF\'s, of 0 to 4 arguments (more: vx_tmain\'s)',
  'vx_ttself:  .word       ' + [0, 1, 2, 3, 4].map(m => main[OPI.TSELF] === '0' ? '0' : 'vxt_tself' + m).join(', '));
lines.push('', '; The rare ops\' with templates (EXT\'s: VX_GETB on)',
  'vx_txt:     .word       ' + ['getb', 'putb', 'andc', 'orac', 'shlc', 'shrc'].map(n => 'vxt_' + n).join(', '));
lines.push('', '; BLOCK\'s template\'s length (0: none): its data is past it and its stub (the blocks\' table\'s, a block\'s parent\'s)',
  'VXT_BLOCK_D     = ' + (main[OPI.BLOCK] === '0' ? '0' : 'vxt_block_e - vxt_block_c'));
fs.writeFileSync(out, lines.join('\r\n') + '\r\n');
console.log(T.length + ' templates');
