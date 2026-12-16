; con_io.asm -- interrupts and the keyboard's rows, ZX Spectrum. CONFIG runs with interrupts off
; and reads the keyboard itself: the card's window hides the Spectrum's ROM, so nothing of it
; may be called.

    SECTION code_user
    PUBLIC  _con_di
    PUBLIC  _con_row
    PUBLIC  _con_resumable
    PUBLIC  _con_resume

; While its NMI menu runs CONFIG over a program, the card's ROM keeps JP <the way back> here, in
; its own RAM; otherwise 0
CFG_BACK EQU 3FDDh

; con_di(): interrupts off for good
_con_di:
    di
    ret

; con_row(row), fastcall: L = a half-row's address high byte; the ULA answers every even port
_con_row:
    ld      b,l
    ld      c,0FEh
    in      a,(c)
    ld      l,a
    ld      h,0
    ret

; con_resumable(): L = 1 while the way back is there
_con_resumable:
    ld      hl,0
    ld      a,(CFG_BACK)
    cp      0C3h
    ret     nz
    inc     l
    ret

; con_resume(): the ROM puts the program back as the NMI found it
_con_resume:
    jp      CFG_BACK
