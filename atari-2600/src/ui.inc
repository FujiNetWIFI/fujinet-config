; ui.inc -- list helpers shared by the screens that have a cursor.
;
; Every list here marks its selection with a '>' in column 0, and the
; cartridge puts the selection bar behind the lowest row that has one, so the
; '>' is all a screen says about its cursor. It stays readable on a monochrome
; TV, where the bar does not show.
;
; Moving that '>' changes two characters. Recomposing the two rows to do it
; means HAVING their text, and on the WiFi screen a row's text arrives one
; GET_SCAN_RESULT at a time -- so every cursor step would cost two round
; trips, and a held stick would queue them faster than they could drain. The
; cartridge's FN_BLIT_TCELL pokes a single cell instead, which needs no text
; and no transaction at all.

; ---------------------------------------------------------------------------
; UICELL -- put character A at row X, column Y.
UICELL: sta     FNRSEL+FH_BLTSL         ; the character
        lda     #0
        sta     FNRSEL+FH_BLTSH

        ; dst = row * 36 + col, which passes a byte: row * 9, then * 4 with the
        ; carries counted in X.
        stx     CFTMPA
        txa
        asl     a
        asl     a
        asl     a                       ; row * 8
        adc     CFTMPA                  ; row * 9, at most 117; carry clear
        ldx     #0
        asl     a                       ; row * 18
        asl     a                       ; row * 36
        bcc     UIC1
        inx
UIC1:   sty     CFTMPA
        clc
        adc     CFTMPA
        bcc     UIC2
        inx
UIC2:   sta     FNRSEL+FH_BLTDL
        stx     FNRSEL+FH_BLTDH
        lda     #0
        sta     FNRSEL+FH_BLTCN         ; unused by this transform
        lda     #FB_TCELL
        jmp     FNBGO

; ---------------------------------------------------------------------------
; UIGUT -- move a list's cursor gutter: blank column 0 of row A, then mark
; column 0 of row X. Four stores each and not one byte of the rows' text.
UIGUT:  stx     CFTMPB          ; the row to mark
        tax                     ; the row to clear
        ldy     #0
        lda     #' '
        jsr     UICELL          ; clobbers CFTMPA, never CFTMPB
        ldx     CFTMPB
        ldy     #0
        lda     #'>'
        jmp     UICELL
