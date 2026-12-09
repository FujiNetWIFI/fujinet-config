; boot.asm -- CONFIG bank 5: mount the image and hand the console over.
;
; Entered with the cartridge's path buffer 0 holding the FULL PATH of the file
; to boot -- the browser appends the filename to the working directory before
; it crosses, the lobby writes a literal -- so this bank takes no argument and
; touches no console RAM to get one. That is also what makes failure cheap:
; FP_POP drops the filename again and the browser is back in its directory.
;
; What happens on success is worth stating plainly: MOUNT_IMAGE makes the
; server push the ROM to the cartridge, and FNSWAP then replaces every byte of
; the 4K window with it. The swap stub runs from console RAM because the code
; that triggered the swap is not there afterwards. Nothing returns.
;
; The progress bar is the reason this is a screen rather than a spin loop. The
; firmware pushes the whole image BEFORE it answers MOUNT_IMAGE, so the mount
; is launched and watched a frame at a time, never waited for.
;
; The bar is the 36-column kernel's band: a green row whose playfield the
; kernel reads from BTPF1/BTPF2 every frame, so the 6507 moves it while the
; push keeps the cartridge from rebuilding any kernel code. The playfield is a
; black mask over the green that opens from both sides as the image arrives.

        CPU     6502
        INCLUDE "vcs.inc"

        INCLUDE "fujinet.inc"
        INCLUDE "cfgdefs.inc"

FNLSWAP EQU     1               ; this is the bank that hands the console over
FNLWTX  EQU     1
FNLSEND EQU     1               ; MOUNT_IMAGE is launched, not waited for

BTROWP  EQU     2               ; the path being booted
BTROWB  EQU     5               ; the progress bar
BTROWE  EQU     ROWERR          ; the error line
BTROWH  EQU     ROWERR+1        ; "DO NOT POWER OFF"
BTSTEPS EQU     16              ; the mask's bits on each side: PF1, then PF2
BTFAILW EQU     180             ; frames to hold a failure before going back
BTWAITS EQU     75              ; seconds without progress before giving up:
                                ;   past the cart's own 60s, so it is the
                                ;   cart's timeout that normally shows
CFCELL  EQU     CFMENU          ; bar steps drawn: one tick per new one. This
                                ;   bank has no menu.

        ORG     $1000

; The kernel, with the bar row as its band.
START:  lda     #1
        sta     FNRSEL+FH_BLTSL
        lda     #BTROWB
        sta     FNRSEL+FH_BLTSH
        lda     #BTPF1
        sta     FNRSEL+FH_BLTDL
        lda     #COLHI
        sta     FNRSEL+FH_BLTCN
        lda     #FB_K36
        jsr     FNBGO
        lda     #0
        sta     CFERR
        sta     CFSTEP
        sta     CFMOPN
        sta     CFN             ; last percentage drawn
        sta     CFCELL
        lda     #CUEUP          ; it plays on through the round trip
        jsr     SNDCUE

        jsr     DRAW            ; the empty bar, which sets BTPF1/BTPF2

        ; SET_DEVICE_FULLPATH is one short round trip, taken with the screen
        ; still blanked. MOUNT_IMAGE is the whole push, so it is launched and
        ; APPVBL watches it.
        jsr     SDFP
        lda     CFERR
        bne     BTBAD
        jsr     MIMG
        lda     #BT_WAIT
        sta     CFSUB
        jsr     WDRST
        jmp     BTRUN

BTBAD:  jsr     BTDIE
        jsr     SHOWERR
BTRUN:  jsr     DINIT
        jmp     DLRUN

; ---------------------------------------------------------------------------
; APPVBL -- watch the push. FN_R_BOOT_PCT is painted by the cartridge as the
; image arrives, so the bar costs no transaction at all.
APPVBL: lda     CFSUB
        cmp     #BT_WAIT
        beq     AVWAIT
        cmp     #BT_FAIL
        beq     AVFAIL
        cmp     #BT_JING
        beq     AVJING

; BT_GO: the answer came after the whole push, so the boot state is final.
AVJUDG: lda     FNBST
        cmp     #FNBRDY
        beq     AVGO
        cmp     #FNBFAIL
        beq     AVDIED

; Answered with nothing pushed: the server mounted the file as a disk image.
        jsr     BTDIE
        jsr     SNDERR
        lda     #(TNOROM)&$FF
        sta     FNPTRL
        lda     #(TNOROM)>>8
        sta     FNPTRH
        lda     #BTROWE
        jmp     FNRSTR

AVGO:   ldy     #BTSTEPS        ; the whole bar, while the cue plays
        jsr     BAR2
        jsr     FNBLK           ; a cue ahead of the swap: the cart arms it
                                ;   asynchronously, after this store
        lda     #BT_JING
        sta     CFSUB
        lda     #CUEOK
        jmp     SNDCUE

; The cue is let finish before the swap, which silences the TIA and leaves
; the sound to the game.
AVJING: lda     SNDVOL
        bne     AVDONE
        jmp     FNSWAP          ; does not return

AVDIED: lda     FNBER
        sta     CFERR
        lda     #6
        sta     CFSTEP
        jsr     BTDIE
        jsr     SHOWERR
AVDONE: rts

; BTDIE -- the failure screen's state and title; the caller says why.
BTDIE:  lda     #BT_FAIL
        sta     CFSUB
        lda     #BTFAILW
        sta     CFTMR
        jmp     TFAILR

; A failure is held on screen long enough to read, then the browser gets its
; directory back -- FP_POP drops the filename this bank was given.
AVFAIL: dec     CFTMR
        bne     AVDONE
        jsr     FNWPOP
        lda     #BANKDIR
        jmp     CFGOTO          ; does not return

; BT_WAIT: until FNACKS matches, no register write. A READY or FAILED seen
; now may be left from an earlier boot; only a transfer's percent is ours.
AVWAIT: lda     FNACKS
        cmp     FNSEQ
        beq     AVREP
        lda     FNBST
        cmp     #FNBXFR
        bne     AVDOG
        lda     FNBPC           ; only redraw when it actually moved
        cmp     CFN
        beq     AVDOG
        sta     CFN
        jsr     WDRST
        jmp     BAR

; No answer and no progress for BTWAITS seconds.
AVDOG:  dec     CFTMR
        bne     AVDONE
        lda     #60
        sta     CFTMR
        dec     CFMLEN
        bne     AVDONE
        lda     #FNEWAIT
        bne     AVMERR          ; always

; The answer, judged as FINISH judges one.
AVREP:  lda     FNERR
        bne     AVMERR
        jsr     FNACK
        bne     AVMERR
        lda     #BT_GO
        sta     CFSUB
        jmp     AVJUDG

AVMERR: sta     CFERR
        lda     #5
        sta     CFSTEP
        jsr     BTDIE
        jmp     SHOWERR

; WDRST -- restart the no-progress watchdog.
WDRST:  lda     #60
        sta     CFTMR
        lda     #BTWAITS
        sta     CFMLEN          ; this bank has no menu
        rts

; ---------------------------------------------------------------------------
; BAR -- the band for CFN percent: Y = pct * 16 / 100 steps, each opening one
; playfield bit on both sides. Zero-page stores only, so it costs no
; transaction and moves while the push is out.
BAR:    lda     CFN
        cmp     #100
        bcc     BAR1
        lda     #99
BAR1:   ldy     #0
BARL:   cmp     #6              ; 99 / 6 = 16: full only at the very end
        bcc     BAR2
        sec
        sbc     #6
        iny
        cpy     #BTSTEPS
        bcc     BARL
BAR2:   cpy     CFCELL
        beq     BAR3
        sty     CFCELL
        lda     #CUETIK
        jsr     SNDCUE
BAR3:   lda     #$FF            ; all masked, then open Y bits from outside in:
        sta     BTPF1           ;   PF1's from bit 7 down, then PF2's from
        sta     BTPF2           ;   bit 0 up, as the mirrored playfield lies
        cpy     #0
        beq     BAR9
BAR4:   lda     BTPF1
        beq     BAR5
        lsr     BTPF1
        jmp     BAR6
BAR5:   asl     BTPF2
BAR6:   dey
        bne     BAR4
BAR9:   rts

; ---------------------------------------------------------------------------
; SDFP -- SET_DEVICE_FULLPATH(slot, host, mode, <the full path>). One store
; emits all 256 payload bytes from the cartridge's own buffer.
SDFP:   lda     #FNDEVF
        sta     FNDEV
        lda     #FNCSDFP
        sta     FNCMD
        lda     #3
        sta     FNNPR
        jsr     FNBEG
        lda     #DEVSLOT
        jsr     FNPB
        lda     CFHOST
        jsr     FNPB
        lda     #FMREAD
        jsr     FNPB
        jsr     FNWTX
        lda     #4
        sta     CFTMPA
        jmp     FINISH

; MIMG -- launch MOUNT_IMAGE. This is what starts the push.
MIMG:   lda     #FNDEVF
        sta     FNDEV
        lda     #FNCMIMG
        sta     FNCMD
        lda     #2
        sta     FNNPR
        jsr     FNBEG
        lda     #DEVSLOT
        jsr     FNPB
        lda     #FMREAD
        jsr     FNPB
        jmp     FNSEND

FINISH: jsr     FNGO
        sta     CFERR
        cmp     #FNEOK
        bne     FINE
        jsr     FNACK
        sta     CFERR
        cmp     #FNEOK
        beq     FINOK
FINE:   lda     CFTMPA
        sta     CFSTEP
FINOK:  rts

; ---------------------------------------------------------------------------
DRAW:   jsr     FNCLS
        lda     #(TTITLE)&$FF
        sta     FNPTRL
        lda     #(TTITLE)>>8
        sta     FNPTRH
        lda     #0
        jsr     FNRSTR

; The path, tail-anchored: the interesting end of "/games/atari/thing.bin" is
; the right-hand end.
        lda     #FP_SEL0
        sta     FNRSEL+FH_PATHO
        lda     FNPLNL
        sec
        sbc     #TCOLS
        bcs     DRW1
        lda     #0
DRW1:   sta     FNRSEL+FH_BLTSL
        lda     #0
        sta     FNRSEL+FH_BLTSH
        lda     #BTROWP
        sta     FNRSEL+FH_BLTDL
        lda     #0
        sta     FNRSEL+FH_BLTDH
        lda     #TCOLS
        sta     FNRSEL+FH_BLTCN
        lda     #FB_PATH
        jsr     FNBGO

        lda     #0
        sta     CFN
        sta     CFCELL
        jsr     BAR

        lda     #(THINT)&$FF
        sta     FNPTRL
        lda     #(THINT)>>8
        sta     FNPTRH
        lda     #BTROWH
        jmp     FNRSTR

TFAILR: lda     #(TFAILT)&$FF
        sta     FNPTRL
        lda     #(TFAILT)>>8
        sta     FNPTRH
        lda     #0
        jmp     FNRSTR

SHOWERR: jsr    SNDERR
        lda     #BTROWE
        jsr     FNROWA
        lda     #'E'
        sta     FNRSEL+FH_TCHR
        lda     CFSTEP
        jsr     FNHEX
        lda     #' '
        sta     FNRSEL+FH_TCHR
        lda     CFERR
        jsr     FNHEX
        jmp     FNENDR

TTITLE: DB      "BOOTING",0
TFAILT: DB      "BOOT FAILED",0
THINT:  DB      "DO NOT POWER",0
TNOROM: DB      "NOT A ROM",0

; Row colours: the path, and the error and the hint at the bottom.
RCOLTB: DB      COLTTL,COLTXT,COLPTH,COLTXT,COLTXT,COLHI
        REPT    BTROWE-BTROWB-1
        DB      COLTXT
        ENDM
        DB      COLERR,COLHNT
        IF      *-RCOLTB<>TROWS
        FATAL   "RCOLTB is not one byte per row"
        ENDIF

        INCLUDE "fujilib.inc"
        INCLUDE "fujidisp36.inc"

        END
