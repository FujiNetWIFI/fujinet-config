; Disk II boot sector that hands a cold boot on to the FujiNet's SmartPort card,
; so a machine that boots slot 6 first reaches CONFIG without Reset and PR#n.
; It looks for THE_FUJI on each SmartPort card's chain, slot 7 down, and runs
; that card's boot code. A chain set up before the FujiNet answered is set up
; again with INIT on a second pass.

        .setcpu "6502"

COUT    := $FDED
BASIC   := $E000

CMD_STATUS = $00
CMD_INIT   = $05
DIB_NAME   = 4                  ; length byte, then the name

buf     := $0900                ; device count, then each DIB

        .segment "CODE"

        .byte   1               ; sectors for the boot ROM to load

        lda     $C088,x         ; X = slot * 16: stop the drive the ROM started
        lda     #0
        sta     init_pass
pass:   lda     #$C7
        sta     page
slot:   lda     page
        sta     sig+2
        sta     entry+2
        sta     boot+2
        ldx     #3
check:  ldy     sig_off,x
sig:    lda     $C700,y
        cmp     sig_val,x
        bne     next_slot
        dex
        bpl     check

entry:  lda     $C7FF           ; SmartPort entry is $CnFF + 3
        clc
        adc     #3
        sta     call+1
        lda     page
        sta     call+2

        lda     #0
        sta     unit
        sta     code
        lda     init_pass
        beq     count
        lda     #CMD_INIT
        ldx     #1
        jsr     sp_cmd
count:  jsr     status
        bcs     next_slot
        lda     buf
        sta     units
        lda     #3              ; DIB
        sta     code

next_unit:
        inc     unit
        lda     units
        cmp     unit
        bcc     next_slot
        jsr     status
        bcs     next_unit
        ldx     #name_end - name
        cpx     buf + DIB_NAME
        bne     next_unit
match:  lda     buf + DIB_NAME,x
        cmp     name - 1,x
        bne     next_unit
        dex
        bne     match
boot:   jmp     $C700

next_slot:
        dec     page
        lda     page
        cmp     #$C0
        bne     slot
        lda     init_pass
        bne     not_found
        inc     init_pass
        jmp     pass

not_found:
        ldx     #0
print:  lda     text,x
        beq     basic
        jsr     COUT
        inx
        bne     print
basic:  jmp     BASIC

status: lda     #CMD_STATUS
        ldx     #3
sp_cmd: sta     cmd
        stx     params
call:   jsr     $0000
cmd:    .byte   0
        .word   params
        cmp     #1              ; carry from the result code, 0 = no error
        rts

.macro  hiasc   str
        .repeat .strlen(str), idx
        .byte   .strat(str, idx) | $80
        .endrepeat
.endmacro

params: .byte   0
unit:   .byte   0
        .word   buf
code:   .byte   0

sig_off: .byte  1, 3, 5, 7
sig_val: .byte  $20, $00, $03, $00
name:   .byte   "THE_FUJI"
name_end:
text:   .byte   $8D
        hiasc   "NO FUJINET FOUND ON A SMARTPORT"
        .byte   $8D, 0

page:   .byte   0
units:  .byte   0
init_pass:
        .byte   0
