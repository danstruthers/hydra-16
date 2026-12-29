; ****************************************************************************
; pack.inc - what a compressed channel's shared bank has in it, at $8000: a stream's (pack.s), a file's (pieces.s)

RING            = BANK_WINDOW                               ; (4K) The last plain bytes
RING_END        = RING + $1000
Z_LOWS          = RING_END                                  ; (4 pages) The packer's table: places' low bytes ...
Z_HIGHS         = Z_LOWS + $400                             ; (4 pages)   and high ones (0: none)
Z_BUF           = Z_HIGHS + $400                            ; (to ZS) The packed bytes, coming or going
ZP_BUF          = Z_LOWS                                    ; (to ZS) A file's: a piece's packed bytes
Z_PIECE         = 1024                                      ; A record's plain bytes at most
Z_HEADER        = 6
Z_MAGICS        = 4
Z_OUTH          = Z_BUF + Z_MAGICS                          ; Going: the magic (the first record's), the header ...
Z_OUTP          = Z_OUTH + Z_HEADER                         ;   and the bytes
Z_WORST         = Z_PIECE + Z_PIECE / 8 + 4                 ; (All plain bytes, and the flags)
Z_REGS          = 24                                        ; r2-r13
Z_RAW           = $80                                       ; The packed length's high byte: plain bytes
Z_END           = $FF                                       ; ZS_ERR: the stream has ended

ZS              = $9E00                                     ; ---- What's known of it
ZS_LOCK         = ZS + 0                                    ; The task in a call on it, + 1 (0: none)
ZS_PHASE        = ZS + 1                                    ; Coming: 0 the magic's wanted, 1 a header, 2 its bytes
ZS_ERR          = ZS + 2                                    ; Coming: what every read gives from here (0: nothing yet)
ZS_POS          = ZS + 3                                    ; (2) The next record's place in the ring
ZS_HAVE         = ZS + 5                                    ; (2) Coming: plain bytes not yet read ...
ZS_AT           = ZS + 7                                    ; (2)   and where they are
ZS_GOT          = ZS + 9                                    ; (2) Coming: the bytes there of what's wanted ...
ZS_WANT         = ZS + 11                                   ; (2)   and how many are
ZS_CRC          = ZS + 13                                   ; (2) The CRC so far
ZS_PEND         = ZS + 15                                   ; (2) Going: packed bytes not yet sent ...
ZS_NEXT         = ZS + 17                                   ; (2)   and where they are
ZS_FIRST        = ZS + 19                                   ; Going: <> 0, nothing's been sent (the magic's to go)
ZS_BUF          = ZS + 20                                   ; (2) The call's: the caller's buffer ...
ZS_LEFT         = ZS + 22                                   ; (2)   the bytes still to do ...
ZS_TOTAL        = ZS + 24                                   ; (2)   those done ...
ZS_N            = ZS + 26                                   ; (2)   this piece's ...
ZS_UBANK        = ZS + 28                                   ;   and its own bank at $8000 ...
ZS_UU           = ZS + 29                                   ;   and U
ZS_HDR          = ZS + 30                                   ; (6) The record's header, coming
ZS_LAST         = ZS + 36                                   ; (2) An unpacked record's end
ZS_FILE         = ZS + 38                                   ; <> 0: a file's, in pieces:
ZS_OFS          = ZS + 39                                   ; (4) the call's offset in it ...
ZS_PLACE        = ZS + 43                                   ; (3) the piece in the ring's: its high three bytes ...
ZS_PLEN         = ZS + 46                                   ; (2)   and its length (0: none's there)
ZS_KEEP         = ZS + 48                                   ; (Z_REGS) r2-r13
ZS_CLEAR        = 48                                        ; (Cleared as it starts)
.assert     ZP_BUF + PIECE_SIZE - 512 = ZS .and RING_END - RING = PIECE_SIZE, error, "pack.s: a file's piece and its packed bytes, a block fewer"
.assert     Z_OUTP + Z_WORST <= ZS .and Z_BUF + Z_WORST <= ZS, error, "pack.s: the packed bytes run into ZS"

.global     z_given, z_unpiece                              ; pack.s's, for pieces.s
.global     z_pread                                         ; pieces.s's, for pack.s
