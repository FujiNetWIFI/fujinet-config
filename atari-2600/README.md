# CONFIG for the Atari 2600

Standalone, like `../intv/`, `../coleco/` and `../channelf/`: the shared `src/`
core assumes a keyboard, four device slots and kilobytes of buffers, and this
console has a joystick, one device slot and 128 bytes of RAM.

Feature parity with `../intv/` — WiFi setup, host slots, browsing, copy, the
Game Lobby and boot — on a machine with a twelve-column display and no text
mode at all.

## Building

    make                # build/config.bin, 16384 bytes
    make rom.h          # bake it into the cartridge firmware
    ./run.sh <harness>  # run it in MAME

Needs [Macroassembler AS](http://john.ccac.rwth-aachen.de:8000/as/) (`asl` and
`p2bin`, on `PATH` or in `~/asl`) — the same assembler the Channel F, Arcadia
and Odyssey² ports use. Not dasm: it is not installed in CI, and `src/vcs.inc`
is written from the hardware register map rather than copied from the dasm
world's `vcs.h`, which is not redistributable.

`$FN2600` (default `~/Workspace/fujinet-firmware/pico/atari-2600`) is the
cartridge's own tree. Two things live there and must not be forked: the mailbox
header this port's equates mirror, and the MAME cartridge device.

## The machine

|  |  |
|---|---|
| Display | **12 columns × 21 rows.** A 3×5 glyph in a 4×6 cell. |
| Console RAM | 128 bytes, of which the stack takes the top. About forty are free. |
| ROM | Seven 2K banks plus a fixed 2K half. Only zero page crosses a bank switch. |
| Input | Joystick, one button, SELECT and RESET. |

**The cartridge composes the glyphs.** There is no framebuffer and no character
generator; the RP2040 renders ASCII into the exact shape a 48-pixel player
kernel wants and publishes six 128-byte planes, and the 6507 does nothing but
stream them into `GRP0`/`GRP1` on a cycle-exact schedule (`src/fujidisp.inc`).

**Colour is per row, set on the blank line.** The sixth line of every cell is
blank in the font, so the kernel never streams it: it blanks the players there
and sets the next row's text colour (`RCOLTB`, one byte per row, each bank its
own) and the playfield. The playfield draws a light-blue frame, a title strip,
and a **selection bar** behind whichever row has a `>` in column 0 — `VBTAIL`
finds it in the planes each frame, so no screen has to say where its cursor is,
and an open menu's wins because it is lower. The `>` stays: it is still the
selection on a monochrome TV, and it is why content gets eleven columns.
On the boot screen the bar is the progress bar: it closes in from both sides
as the image arrives, drawn by the 6507 because the RP2040 defers cell blits
while a transaction is out.

**A frame never runs late.** A frame's work (input, and any transaction) runs
in the vertical blank, up to a mark a few lines short of the picture.
Work that is not done by then keeps the frame blank: `FNFCHK`, called from
`FNGO`'s spin and the other long loops, times the rest of the frame and its
VSYNC. The picture always starts on line 40, and the TV never loses VSYNC
while CONFIG talks to the FujiNet.

**Sound is TIA channel 0, from the fixed tail.** A tick for each stick step, a
blip for FIRE, a two-tone when SELECT opens a menu, a low beep with every error
line, and for a boot a rising tone, a tick per bar cell and C-E-G-C, played out
before the swap. Every frame ticks it, blank ones too, and AUDV0 is written
every tick: no cue can be left holding a note.

**Almost nothing lives in console RAM.** The working directory, the filter, a
pending copy's source path and the text being typed are all 256-byte strings
held in the cartridge. The console holds a cursor and a handful of flags.

## Screens

| Bank | Screen | Keys |
|---|---|---|
| 0 | Host slots | ↑↓ move, FIRE mount and browse (on GAME LOBBY, boot the lobby), SELECT menu |
| 1 | Browser | ↑↓ move, ←→ page, ← at page 0 goes up, FIRE descend or boot, SELECT menu |
| 2 | Adapter info, and the copy | FIRE or SELECT back; the copy returns by itself or on FIRE |
| 3 | Keyboard | ↑↓←→ move the grid, FIRE type, SELECT menu |
| 4 | WiFi | ↑↓ move, FIRE pick, SELECT skip |
| 5 | Boot | progress bar; FIRE dismisses a failure |
| 6 | Action menu | ↑↓ move, FIRE choose, SELECT close |

**A name too long for its row scrolls.** Rest the cursor on one and, after about
a second, the full name bounces through the row, pausing at each end; any press puts
it back. The browser marks which rows were cut as it lists them, so resting on
a short name costs nothing, and the full name comes from one directory walk that
stays in the reply window, so a step is no round trip.

**SELECT opens an action menu.** The Intellivision reaches info, the lobby,
rename, filter, copy and up-a-level with a twelve-key keypad; this console has
three buttons and twelve columns to name anything in. A chord or a long press
would fit, but neither prints itself, and on a console with no manual an
undiscoverable binding is the same as no binding. The hosts menu carries INFO,
RENAME and WIFI; the browser's carries UP DIR, FILTER, INFO, COPY and
COPY HERE; the keyboard's carries ACCEPT, CANCEL and CLEAR. The lobby needs no
menu: it is a GAME LOBBY row under the eight slots, as on the 5200, and boots
`ec.tnfs.io/atari2600/lobby.a26`.

## The keyboard

Twelve columns by eight rows is 96 cells and ASCII 32..127 is 96 characters, so
**the cursor position is the character**: `ch = 32 + row*12 + col`, with the
last cell as backspace. No shift key, no paging. The Intellivision uses six
rows of sixteen for the same trick; sixteen columns do not exist here, and the
transpose is what makes it fit.

The cursor is a `^` on the blank line under its row, because colour is per row
and a cell cannot be picked out; that row is green. The double spacing that makes room for it also makes 4×6
cells far easier to read.

## What the cartridge had to learn

This port needed six additions to `$FN2600`, all in the mailbox:

- **Four path buffers** (`FN_PATH_SEL0..SEL3`) rather than one. `OPEN_DIRECTORY`
  carries a path *and* a filter in one payload; a pending copy's source has to
  survive the user browsing away to another host; and an edit has to be
  cancellable.
- **`FN_PATH_POPCH`** — drop one character. `FN_PATH_POP` drops a whole
  component, which is right for `..` and useless for typing.
- **`FN_PATH_SEED` / `FN_PATH_COMMIT`** — the edit cycle. Cancel is simply never
  committing, so the original is never written to. The Intellivision needs a
  256-byte scratch copy in console RAM to get the same guarantee.
- **`FN_BLIT_PATH`** — render a buffer into a text row. These pages are
  write-only, so this is the only way to see what has been typed. It is also
  what finally gives the browser a path row.
- **`FN_BLIT_TCELL`** — poke one cell. Moving a list cursor changes two
  characters, and recomposing the rows to do it means having their text — which
  on the WiFi screen arrives one `GET_SCAN_RESULT` at a time. Without this,
  every cursor step costs two round trips.

## Scope

Implemented: WiFi (status, scan, custom SSID, passphrase, connect), eight host
slots (list, mount, rename), browsing (paging, subfolders, filter, `.cfg`
suppression), host-to-host copy including the `.cfg` sibling, the Game Lobby,
adapter info, mount and boot with a progress bar.

Deliberately out of scope, matching `../intv/` and `../channelf/`: the
device-slot screen, mount/eject, read/write mode toggles, new-disk and appkeys.
Device slot 0 is the only one used. None of them are needed to get from
power-on to a booted game, which is this program's whole job.

`CONFIG_BOOT ($D9)` is never sent. CONFIG is the cartridge's own flash boot ROM,
not a served image, so the flag would only unmount device slot 0 — which
`MOUNT_IMAGE` has just used.

## Known limitations

- **The WiFi list is capped at twelve** with no paging, as on the Intellivision.

## Tests

`emu/*.lua` drive MAME against a live fujinet-pc. They compare **rendered glyph
forms, not decoded text** — at 3×5, `S` and `5` are one picture, so decoding is
lossy and would fail on real filenames.

    ./run.sh menutest     # the action menu opens, walks, cancels, dispatches
    ./run.sh cfgreset     # the sequence survives the RESET switch
    ./run.sh wifitest     # scan; the cursor moves without a round trip
    ./run.sh wififailtest # a stored network never comes up; WFMODE=conn|fail
    ./run.sh edittest     # typing, backspace, and that CANCEL does not write
    ./run.sh accepttest   # ACCEPT really writes a host slot (and restores it)
    ./run.sh pagetest     # .cfg suppression, the path row, the filter
    ./run.sh scrolltest   # a long name slides, and a short one stays put
    ./run.sh copytest     # mark, pick a host, copy, verify by re-listing
    ./run.sh frametest    # pictures on line 40, VSYNC steady while browsing
    BOOT_IMAGE=... CFG_DIR=VCS/ CFG_NAME=DEEP.BIN ./run.sh cfgtest

Most need longer than `run.sh`'s default ten emulated seconds (`SECS=300`).
`pagetest`, `scrolltest`, `copytest` and `frametest` need a `SOAK/` folder of
`.bin`/`.cfg` pairs on host slot 0. They write to a real FujiNet: `lobbytest` puts back the slot it
claims only when the boot fails (once the lobby runs it sends no input),
`copytest` leaves `soak2k.bin` in the root for the shell to delete, and
`accepttest` assumes slot 3 is empty and leaves it empty.

The raster check is `$FN2600/emu/dispcheck.py`, which treats anything brighter
than the background as ink, so run it on `MONO=1 ./build.sh`: every row white,
the frame and bar black, and not one instruction different. `emu/setslot.lua`, `emu/listhost.lua` and `emu/probe.lua`
are tools rather than tests: they set a host slot, list one, and report where
the keyboard's caret actually is. The last found a cursor that tracked
perfectly and still typed the wrong character -- the action menu and the grid
were sharing a zero-page byte.

The cartridge side has its own gates: `make -C $FN2600/firmware/host_test`,
`tools/checkdefs.py` (the equates must match the firmware header, checked before
anything is assembled) and `tools/checkrom.py` (no reads of the write-only
pages, no read-modify-write on them, no indirect stores).

## Notes for anyone changing this

**A bank that grows past `$17FF` is silently truncated** by `p2bin -r`, and the
client then jumps into whatever the next bank has at that offset. `build.sh`
asks p2bin how many bytes landed in the half that belongs to the mailbox and
fails the build if the answer is not zero. It also prints every bank's headroom
on every build; watch it shrink.

**Equates go in a different file from code.** `src/fujinet.inc` is included
before the `ORG`, `src/fujilib.inc` inside it. Getting that wrong assembles the
whole transport at `$0000` and every `jsr` becomes `20 00 00` — which assembles
cleanly and fails at run time.

**The text planes survive a bank switch**, so a screen that does not paint a row
inherits whatever was there. Every `DRAW` starts with `FNCLS`.

**The sequence number comes from the cartridge**, never a counter in RAM: this
connector has no reset line, so the RESET switch restarts the 6507 and leaves
the cartridge running.

**The path buffers survive a console reset too.** `CFCOLD` empties all four and
selects buffer 0.

**The sixth line of every cell belongs to the kernel.** A glyph that inked it
would not be drawn.

**The fixed tail has fixed entry points**, in `src/cfgdefs.inc`: `CFGOTO`, the
`SND*` routines and `VBTAIL`. `config.asm` fails the build if one runs into the
next; there are eight bytes spare.

**Library routines only some banks call are opt-in**: a bank defines `FNLCHK`,
`FNLRRPL`, `FNLPATH`, `FNLWTX` or `FNLSWAP` to get them. Forgetting one fails
the assembly, not the program.
