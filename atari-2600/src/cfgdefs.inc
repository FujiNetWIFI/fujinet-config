; cfgdefs.inc -- what all three CONFIG banks agree on.
;
; Equates only, so this is included BEFORE the ORG, next to fujinet.inc.
;
; The banks do not share code, they share ZERO PAGE. A bank switch replaces
; every byte of $1000-$17FF -- there is no fixed code region to put a common
; library in, because the high 2K is the mailbox in its entirety -- so each
; bank carries its own copy of fujilib and fujidisp and the only thing that
; crosses is these variables and whatever the cartridge is holding.
;
; What the cartridge is holding matters more than what is here: the working
; directory is 256 bytes in the cart (see FN_HOT_PATH_CH), so descending into
; a subfolder costs this console nothing at all.

; The bank trampoline, at a FIXED address because the banks are assembled
; separately and each has to be able to call it by number. It is the first
; thing in the fixed tail, so cfgtail.asm ORGs here and the address cannot
; drift away from this equate.
CFGOTO  EQU     FNTAIL
KGO     EQU     CFGOTO+3        ; CFGOTO without the stack reset: bank A, $1000

; The rest of the tail's entry points, for the same reason. config.asm ORGs
; each one at its equate and fails the build if the routine before it runs
; into it.
SNDTIK  EQU     $1F2A           ; one frame of sound
SNDERR  EQU     $1F49           ; play the error beep
SNDMNU  EQU     $1F4D           ; play the menu's two-tone
SNDCUE  EQU     $1F4F           ; play cue A
SNDKEY  EQU     $1F63           ; a click for input mask A; A is preserved
VBTAIL  EQU     $1F75           ; the frame's blanking work, then VBLANK off

; Cue offsets into the tail's SNDTAB, checked there.
CUETIK  EQU     1               ; a stick step
CUEBLP  EQU     4               ; FIRE
CUEMNU  EQU     7               ; SELECT opens a menu
CUEERR  EQU     11              ; an error line
CUEUP   EQU     15              ; a boot begins
CUEOK   EQU     21              ; the image is in

; ---------------- the display ----------------
; Every bank draws on the 36-column kernel (fujidisp36.inc), which the
; cartridge generates from the text it is sent.
TROWS   EQU     K36ROW
TCOLS   EQU     K36COL

; NTSC text colours, one per row. The title strip and the selection bar are
; the cartridge's (vcs_k36.h); the boot bar's green is COLHI.
        IFDEF   MONO
COLTTL  EQU     $0E
COLPTH  EQU     $0E
COLTXT  EQU     $0E
COLERR  EQU     $0E
COLHNT  EQU     $0E
COLHI   EQU     $0E
        ELSE
COLTTL  EQU     $1E             ; gold
COLPTH  EQU     $9C             ; light blue
COLTXT  EQU     $0E             ; white
COLERR  EQU     $46             ; red
COLHNT  EQU     $08             ; grey
COLHI   EQU     $C8             ; green: the progress bar, the keyboard caret
        ENDIF

; RCOLS -- a bank's row colour table, RCOLTB: the title, the path row, the
; list, and the bank's own error and hint rows. A bank with any other shape
; writes its TROWS bytes out instead.
RCOLS   MACRO   ERR,HINT,{GLOBALSYMBOLS}
RCOLTB:
RCI     SET     0
        REPT    TROWS
        IF      RCI=0
        DB      COLTTL
        ELSEIF  RCI=1
        DB      COLPTH
        ELSEIF  RCI=ERR
        DB      COLERR
        ELSEIF  RCI=HINT
        DB      COLHNT
        ELSE
        DB      COLTXT
        ENDIF
RCI     SET     RCI+1
        ENDM
        ENDM

BANKHST EQU     0               ; host slots
BANKDIR EQU     1               ; the directory browser
MI_INFO EQU     0               ; CFSUB for the misc bank: the adapter info
MI_COPY EQU     1               ; ... and the copy
BANKMNU EQU     6               ; the SELECT action menu
BANKMSC EQU     2               ; adapter info and host-to-host copy; CFSUB picks
BANKEDT EQU     3               ; the on-screen keyboard
BANKWIF EQU     4               ; wifi: check, scan, pick, connect
BANKBOT EQU     5               ; mount and boot, with a progress bar

; CFCOPY: where a copy has got to. The source's full path lives in cartridge
; buffer 2 from the moment it is marked, which is what lets the user browse
; anywhere -- including onto another host -- without losing it.
CP_IDLE EQU     0
CP_MARK EQU     1               ; a source is marked; pick a destination
CP_DONE EQU     2

; The boot bank's contract, and it is the whole reason it can be a bank of its
; own: THE CARTRIDGE'S PATH BUFFER 0 ALREADY HOLDS THE FULL PATH of the thing
; to boot. The browser appends the filename before it leaves; the lobby builds
; the path from a literal. Boot then needs no argument at all, and on failure
; FP_POP drops the filename and puts the browser back where it was.
BT_GO   EQU     0               ; MOUNT_IMAGE answered: judge the boot state
BT_FAIL EQU     1
BT_JING EQU     2               ; the image is in; its cue is playing
BT_WAIT EQU     3               ; MOUNT_IMAGE out: the image is arriving

; The wifi bank's sub-states, in CFSUB. Cold start lands on WS_CHECK because
; CFCOLD zeroes the zero page and WS_CHECK is zero -- which is deliberate:
; this is the first bank the cold stub enters.
WS_CHECK EQU    0
WS_SCAN EQU     1
WS_SELECT EQU   2
WS_CONN EQU     3
WS_FAIL EQU     4

WSMAX   EQU     9               ; networks listed; one screen, no paging
WSROW0  EQU     2               ; first list row; the OTHER row follows them

; Which field the keyboard is editing, in CFEFLD, and what it reports back in
; CFSUB. SSID and the passphrase commit into path buffers 0 and 1; the filter
; into buffer 1 as well, which is safe because WiFi setup and browsing never
; overlap. A host name commits nowhere -- the hosts bank streams it straight
; out of the scratch into the WRITE_HOST_SLOTS payload, so it never needs a
; home of its own.
ED_SSID EQU     0
ED_PASS EQU     1
ED_HOST EQU     2
ED_FILT EQU     3

; CFFLAG bits.
CFF_FILT EQU    $01             ; a filter is set
CFF_WIFI EQU    $02             ; wifi is enabled in the adapter's config
CFF_EDIT EQU    $04             ; an edit is outstanding; CFSUB has its verdict
CFF_MENU EQU    $08             ; the menu answered; CFSUB has the item or MNNONE

ED_NO   EQU     0               ; cancelled
ED_OK   EQU     1               ; accepted

; $80-$A6 is the transport's scratch; $A8-$B3 is ours. The swap stub lands on
; $80-$B9 and nothing there may hold what a boot needs. The stack runs down from
; $FF and must stay above $C0.
CFSEL   EQU     $AA             ; cursor row on the current screen
CFCNT   EQU     $AB             ; rows actually populated
CFHOST  EQU     $AC             ; the mounted host slot
CFPAGE  EQU     $AD             ; directory page, NROWS entries each
CFDEPTH EQU     $AE             ; how far we have descended
CFERR   EQU     $AF             ; the last FNE*
CFSTEP  EQU     $B0             ; where it went wrong, for the error line
CFWANT  EQU     $B1             ; entry index being sought while re-reading
CFFULL  EQU     $B2             ; the last page filled: paging forward is legal
CFKEY   EQU     $B3             ; this frame's newly-pressed input

; $B4-$BF is the parity work's own. Screens that are never live at the same
; time share bytes, which is why several of these are named twice: the action
; menu is not up while the keyboard grid is, and neither is up while the
; browser is bounce-scrolling a filename.
CFMOPN  EQU     $B4             ; the menu bank's: nonzero until an item is chosen
CFSUB   EQU     $B5             ; sub-state within the current bank
CFRET   EQU     $B6             ; bank to return to from a modal screen
CFCOPY  EQU     $B7             ; 0 idle, 1 source marked, 2 picking a host
CFCSRC  EQU     $B8             ; the copy source's host slot
CFFLAG  EQU     $B9             ; bit0 filter set, bit1 wifi enabled
CFTMR   EQU     $BA             ; pauses, connect polls, idle-before-scroll
CFN     EQU     $BB             ; list length: scan results, grid rows
CFMENU  EQU     $BC             ; action-menu cursor  | browser scroll offset
CFMLEN  EQU     $BD             ; action-menu length  | browser scroll direction
CFELEN  EQU     $BE             ; characters typed so far
CFEFLD  EQU     $BF             ; which field is being edited

; Scratch, inside the swap stub's landing ground. Safe because the stub is
; copied there only by FNSWAP, which never returns -- but for the same reason
; nothing here may hold anything a boot needs.
CFTMPA  EQU     $8C
CFTMPB  EQU     $8D

; The keyboard's grid cursor, and deliberately NOT the action menu's CFMENU /
; CFMLEN. The menu is modal OVER the grid, so both cursors are live at the
; same time -- sharing them let two presses aimed at the menu walk the grid's
; column instead, and every character typed afterwards came out two along.
; Nothing else is live while the keyboard is, so the landing ground will do.
EDCOL   EQU     $8F
EDROW   EQU     $90

; The keyboard bank's KeyPortari: the byte it last saw on SWCHA bits 0-6, the
; frames to a held key's repeat, and whether a key has been typed this edit,
; after which the four characters a left stick looks like are characters too.
EDKLST  EQU     $A5
EDKREP  EQU     $A6
EDKTYP  EQU     $A7

; The display's and the sound engine's, in the same landing ground and safe
; for the same reason: the boot bank lets a cue finish before FNSWAP.
BTPF1   EQU     $91             ; the boot bar's playfield mask, PF1 then PF2:
BTPF2   EQU     $92             ;   the kernel reads the pair every frame
SNDPTR  EQU     $94             ; the next note in SNDTAB; 0 is idle
SNDDUR  EQU     $95             ; frames left on this note, minus one
SNDVOL  EQU     $96             ; AUDV0 for this cue; 0 when nothing plays
SAVSP   EQU     $97             ; the stack pointer, while the kernel uses S
RDMAX   EQU     $99             ; the browser's READ_DIR_ENTRY maxlen
K36PAR  EQU     $9D             ; the 36-column kernel's frame: 0 or 4
KTROW   EQU     $9E             ; the row being composed, for its colour
FRMPH   EQU     $9C             ; 1 while a blank frame runs out (FNFCHK)

; The action menu is a bank of its own. A bank enters it with CFSUB = which
; menu (below) and CFGOTO BANKMNU; it comes back with CFF_MENU set in CFFLAG
; and CFSUB = the item chosen, or MNNONE for a cancel. The rows it painted
; over are the caller's to redraw.
MN_HOSTS EQU    0
MN_BROWSE EQU   1
MN_EDIT EQU     2
MNNONE  EQU     $FF

CFCUT   EQU     $9A             ; the browser's rows whose name was cut, one bit
                                ;   each over two bytes ($9A-$9B)

HOSTSLN EQU     32              ; MAX_HOSTNAME_LEN: the stride in the reply
NHOSTS  EQU     8               ; MAX_HOST_SLOTS
DEVSLOT EQU     0               ; this console has one thing to mount into
NAMELN  EQU     2*TCOLS+2       ; READ_DIR_ENTRY maxlen. The firmware cuts a
                                ;   longer name to maxlen-2 characters with
                                ;   "..." in the middle; at 74 the half before
                                ;   it fills the row, so a cut row reads as the
                                ;   name's start, as the scroll does
NAMEMX  EQU     128             ; the same, to boot or descend: a name of
                                ;   NAMELN or more comes back cut with "..."
ROW0    EQU     2               ; the first list row
NROWS   EQU     10              ; list rows
ROWERR  EQU     12              ; where a failure is reported
