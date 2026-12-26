; shalib.inc - the sha library's entries, constants and call macro, for programs in assembly.  Made by tools/apigen.js from spec/: don't edit
; A call (spec/sha.def): XCALL, r15 the entry (its address here), r14 the library's bank (MODINFO finds it, by
; the name "sha"), r13 the RAM bank it works in.  SHACALL SHA_ADD makes one, .A, .X and .Y the entry's, r14 and
; r13 from bytes of the program's, sha_mod and sha_bank.

.macro SHACALL     entry
            pha
            lda         #<(entry)
            sta         r15
            lda         #>(entry)
            sta         r15 + 1
            lda         sha_mod
            sta         r14
            lda         sha_bank
            sta         r13
            pla
            jsr         XCALL
.endmacro

; ---- sha: SHA-256, and HMAC-SHA256 with a key: a hash begun, added to, ended
SHA_INIT        = $A030       ; r13 = the RAM bank
SHA_KEY         = $A033       ; r13 = the RAM bank; r0 = the key; r1 = its length; .A = the flags (SF_)
SHA_ADD         = $A036       ; r13 = the RAM bank; r0 = the bytes; r1 = how many (0: none); .A = the flags (SF_)
SHA_END         = $A039       ; r13 = the RAM bank; r0 = where the hash goes, SHA_SIZE bytes

; ---- constants
SHA_RAM         = 1024        ; The bytes of the RAM bank r13 it works in, from the bank's first
SHA_SIZE        = 32          ; A hash's bytes
SF_TEXT         = $01         ; ADD's and KEY's flags: each byte is a character, hashed as UTF-8 has it (128-255: two bytes)
