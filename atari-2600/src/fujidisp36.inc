; fujidisp36.inc -- the 36-column display: 14 rows of 36 characters in colour.
;
; The kernel is Omegamatrix's "36 Character Kernel (redux)" (AtariAge, 2021),
; used with his permission. Its glyphs are the immediate operands of unrolled
; code, so the CARTRIDGE writes that code from the text it is sent and serves
; it as banks K36BK0 up (firmware vcs_k36.c). This bank does what his bank 0
; does -- the frame, the blank, and the players' set-up -- and jumps in.
;
; Every character is drawn on alternate frames, half of each row's pairs per
; frame, so K36PAR picks which frame's code runs and where the missiles go.
;
; A bank including this enters the kernel at $1000 through KGO and gets it back
; at $17FD, which this file claims, so it must be the bank's last include.
; DINIT sets the TIA up; DLOOP runs frames forever.

VBTIME  EQU     43              ; TIM64T from line 3 to the end of line 39
VBTMIN  EQU     9               ; its last stretch, kept for VBTAIL: the mark
                                ;   that ends a frame's work is this much short
BLKT    EQU     17              ; T1024T from the mark to a blank frame's end
OSL36   EQU     23              ; overscan lines after the kernel; 262 in all

K36P1X  EQU     64              ; his P1_POSITION
K36MX   EQU     143             ; his M0_POS; the odd frame's missiles are 4 on

; ---------------- K36ON: the cartridge renders for this kernel ----------------
; Before a bank draws anything. Turning it on again keeps the text, so the
; action menu opens over the screen beneath it. No band: that is the boot
; bank's, and the cart keeps the last one it was given.
K36ON:  lda     #1
        sta     FNRSEL+FH_BLTSL
        lda     #$FF
        sta     FNRSEL+FH_BLTSH
        lda     #FB_K36
        jmp     FNBGO

; ---------------- DINIT: the TIA set-up every frame shares ----------------
; Three close copies of each player, no vertical delay, and PF0 as a black
; border over the left edge, where the kernel's HMOVE on every line combs.
DINIT:  lda     #0
        sta     VDELP0
        sta     VDELP1
        sta     GRP0
        sta     GRP1
        sta     PF1
        sta     PF2
        sta     COLUPF
        sta     COLUBK
        lda     #$30
        sta     PF0
        lda     #$03
        sta     NUSIZ0
        sta     NUSIZ1
        lda     #$05            ; ball 1 clock, playfield in front, reflected
        sta     CTRLPF
        rts

; ---------------- KPOS: put object X (1 P1, 2 M0, 3 M1) at pixel A ----------------
; His Positioning. The divide loop must not cross a page, and the HMxx store
; must be the absolute,X form for its fifth cycle.
        IF      ((*+3)&$FF)>=$FC
        DS      4
        ENDIF
KPOS:   sec
        sta     WSYNC
KPOS1:  sbc     #15
        bcs     KPOS1
        IF      (KPOS1>>8)<>((KPOS1+3)>>8)
        FATAL   "KPOS's divide loop crosses a page"
        ENDIF
        eor     #7
        asl     a
        asl     a
        asl     a
        asl     a
        DB      $9D,HMP0,$00    ; sta HMP0,x, absolute
        sta     RESP0,x
        rts

; ---------------- NEWFRM: VSYNC, the blanking, and this frame's set-up ----------------
NEWFRM: sta     WSYNC
        lda     #2
        sta     VSYNC
        sta     WSYNC
        sta     WSYNC
        sta     WSYNC
        lda     #0
        sta     VSYNC
        lda     #2
        sta     VBLANK
        lda     #VBTIME-VBTMIN
        sta     TIM64T

; His VBLANK set-up: P1, then the missiles by parity, then the motions every
; kernel line's HMOVE applies. The carry KPOS leaves is part of his sum. X and
; Y are kept, because FNFCHK promises its callers that.
        txa
        pha
        tya
        pha
        lda     #K36P1X
        ldx     #1
        jsr     KPOS
        lda     K36PAR
        eor     #4
        and     #4
        sta     K36PAR
        adc     #K36MX-1
        tay
        inx
        jsr     KPOS            ; M0
        tya
        inx
        jsr     KPOS            ; M1
        sta     WSYNC
        sta     HMOVE
        lda     #$60            ; HMP0: LEFT74_14
        sta     HMP0
        lda     #$C0            ; HMM0, HMM1: LEFT74_4
        sta     HMM0
        sta     HMM1
        asl     a               ; HMP1: RIGHT_8
        sta     HMP1
        pla
        tay
        pla
        tax
        rts

; ---------------- FNFCHK: frames through long work ----------------
; Call it often from anything that can run past the mark. At the mark the
; frame turns blank and its end is timed; at the end, NEWFRM. Keeps X and Y.
FNFCHK: bit     TIMINT
        bpl     FNFC9
        lsr     FRMPH           ; the blank frame is over
        bcs     NEWFRM
        inc     FRMPH
        lda     #BLKT
        sta     T1024T
        txa
        pha
        jsr     SNDTIK          ; a blank frame's sound
        pla
        tax
FNFC9:  rts

; ---------------- DLOOP: draw frames, forever ----------------
; APPVBL is the client's per-frame hook, called while the screen is still
; blanked. A bank's START enters at DLRUN, inside the frame it was switched in.
DLOOP:  jsr     NEWFRM
        jsr     APPVBL
DLRUN:  bit     TIMINT
        bmi     DLBLK           ; the work ran past the mark
        lda     FRMPH
        beq     DLWT
DLBLK:  jsr     FNFCHK
        jmp     DLRUN
DLWT:   bit     TIMINT
        bpl     DLWT
        lda     #VBTMIN
        sta     TIM64T
        jsr     VBTAIL          ; a sound tick, VBLANK off

; The picture. S is the kernel's: its PHA/PHP clear the missiles through it, and
; both frames' first push is ENAM1's. His demo starts the odd frame on ENAM0,
; which leaves M1 on for its first lines. The return address goes to SAVSP and
; nothing may JSR until DLBACK puts it back.
        sta     WSYNC
        tsx
        stx     SAVSP
        ldx     #ENAM1
        txs
        lda     #K36BK0
        ldy     K36PAR
        beq     DLK1
        lda     #K36BK0+K36NBK
DLK1:   jmp     KGO             ; the kernel comes back at $17FD

; ---------------- DLBACK: the bottom edge and the overscan ----------------
DLBACK: ldx     SAVSP
        txs
        sta     WSYNC
        lda     #0
        sta     COLUBK
        lda     #2
        sta     VBLANK
        ldx     #OSL36
OSLP:   sta     WSYNC
        dex
        bne     OSLP
        jmp     DLOOP

; The kernel's last bank selects this bank back from $17FA, so the next fetch
; is $17FD of this one.
        IF      * > K36BACK
        FATAL   "the bank runs into $17FD, where the kernel comes back"
        ENDIF
        ORG     K36BACK
        jmp     DLBACK
