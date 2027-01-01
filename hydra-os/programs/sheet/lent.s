; ****************************************************************************
; lent.s - what sheet lends its bank programs (sheet.h): these are in its exports (the build's sheet.exp), whether it
; uses them itself or not.  The build fails, naming them, if one of the three uses what isn't here (nor in the C library
; in the ROM)
; ****************************************************************************

            .forceimport    tosandax, _act, _amount, _b_altered, _b_block, _b_fetch, _b_give, _b_look, _b_move, _b_put
            .forceimport    _b_shown, _b_store, _b_sweep, _b_take, _b_typed, _b_work, _bc1, _bc2, _br1, _br2, _buf, _bufat
            .forceimport    _bufn, _byte, _cc, _cr, _ended, _final, _first, _flush, _forms, _goc, _gor, _has, _iscsv, _last1
            .forceimport    _lc, _letters, _newname, _nointr, _o_ch, _o_letters, _o_num, _o_str, _ofd, _owrong, _path, _rc
            .forceimport    _relaid, _remove, _rename, _said, _saved, _saying, _text, _told, _undone, _urgent, _ver, _widths
            .forceimport    _worth
