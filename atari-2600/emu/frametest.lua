-- frametest.lua -- every picture starts on line 40 of a 262-line frame.
--
-- Work that outlasts the vertical blank delays the picture, and the screen
-- jumps: the frame is longer and the text starts lower. A transaction that
-- stops VSYNC rolls it. Nothing on the planes shows either, so this times the
-- program's own VSYNC and VBLANK writes.
--
-- Stepping the host list must draw a picture in every frame. Browsing may
-- leave a frame blank while it talks to the FujiNet, but a blank frame must
-- still be within BLANKSLACK lines of 262, so VSYNC keeps its rhythm. Needs
-- the same SOAK/ as pagetest on host slot 0.
--
-- MAME's cart answers inside the store that launches a transaction, so FNGO
-- would never spin. A real cart, or the desktop, takes a round trip: ACKSEQ
-- is held back for LAG seconds after each launch, so the spin is timed too.

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local ROW0, NHROWS, NBROWS = 2, 9, 14   -- host rows with the lobby; browser rows
local LINES, PICTURE, BLANKSLACK = 262, 40, 6
local LINE = 76 / 1193182               -- seconds per scanline, NTSC
local LAG = 0.02                        -- seconds per round trip
local FNRSEL, FR_SEQ, FNCMT, FNACKS = 0x1D00, 0x10, 0x1DFF, 0x1F00

local sp = manager.machine.devices[":maincpu"].spaces["program"]
local fails, waited = 0, 0
local last, pic

-- The stage being judged: its name, whether a frame may be blank, and counts.
local st

local function bad(what)
    st.bad = st.bad + 1
    if st.bad <= 5 then print(string.format("FAIL: %s, %s", what, st.name)) end
end

local function now() return manager.machine.time:as_double() end

_G._ft_vsync = sp:install_write_tap(0x00, 0x00, "vsync", function(_, data)
    if (data & 0x02) == 0 then return end
    local t = now()
    if last and st then
        local lines = math.floor((t - last) / LINE + 0.5)
        st.frames = st.frames + 1
        if pic then
            if lines ~= LINES then bad(string.format("a %d-line frame with a picture", lines)) end
        else
            st.blank = st.blank + 1
            if not st.blankok then
                bad("a frame with no picture")
            elseif math.abs(lines - LINES) > BLANKSLACK then
                bad(string.format("a %d-line blank frame", lines))
            end
        end
    end
    last, pic = t, false
end)

_G._ft_vblank = sp:install_write_tap(0x01, 0x01, "vblank", function(_, data)
    if (data & 0x02) ~= 0 or not last then return end
    pic = true
    local line = math.floor((now() - last) / LINE + 0.5)
    if st and line ~= PICTURE then bad(string.format("a picture starting on line %d", line)) end
end)

-- The launch is FR_SEQ armed, then the commit carrying the sequence. Until
-- LAG has passed, FNACKS reads as the sequence before it.
local armed, held, until_t = false, nil, 0
_G._ft_arm = sp:install_write_tap(FNRSEL, FNCMT, "launch", function(off, data)
    if off == FNCMT then
        if armed then held, until_t = (data - 1) & 0xFF, now() + LAG end
        armed = false
    else
        armed = off == FNRSEL + FR_SEQ
    end
end)
_G._ft_ack = sp:install_read_tap(FNACKS, FNACKS, "ackseq", function(_, data)
    if held and now() < until_t then return held end
    held = nil
end)

local function begin(name, blankok)
    st = {name = name, blankok = blankok, frames = 0, blank = 0, bad = 0}
end
local function finish()
    if st.bad == 0 then
        print(string.format("PASS: %s: %d frames, %d blank, every picture on line %d",
                            st.name, st.frames, st.blank, PICTURE))
    else
        print(string.format("FAIL: %s: %d bad of %d frames", st.name, st.bad, st.frames))
        fails = fails + 1
    end
    st = nil
end

local function read_row(row)
    local s = ""
    for col = 0, T_COLS - 1 do
        local plane, left, k = col // 2, (col % 2) == 0, 0
        for line = 0, 4 do
            local b = sp:readv_u8(T_BASE + plane * T_PLANE_LEN + row * T_CELL_H + line)
            k = (k << 3) | (left and ((b >> 5) & 7) or ((b >> 1) & 7))
        end
        s = s .. (font.glyph[k] or "?")
    end
    return s
end
local function name_at(r) return (read_row(r):sub(2):gsub("%s+$", "")) end
local function find(pred)
    for r = ROW0, ROW0 + NBROWS - 1 do
        if pred(name_at(r)) then return r end
    end
end
local function expect_mark(nrows, row, where)
    local rows = {}
    for r = ROW0, ROW0 + nrows - 1 do
        if read_row(r):sub(1, 1) == ">" then rows[#rows + 1] = r end
    end
    if #rows == 1 and rows[1] == row then
        print(string.format("PASS: the cursor is on row %d %s", row, where))
    else
        print(string.format("FAIL: expected '>' on row %d only %s, found rows {%s}",
                            row, where, table.concat(rows, ",")))
        fails = fails + 1
    end
end

local function joy(f, on) manager.machine.ioport.ports[":joyport1:joy:JOY"].fields[f]:set_value(on and 1 or 0) end
local q, qi, qt = {}, 1, 0
local function enq(k, n, gap) for _ = 1, n do q[#q + 1] = {k = k, gap = gap or 12} end end
local function pump()
    if qi > #q then q, qi, qt = {}, 1, 0 return true end
    local e = q[qi]
    qt = qt + 1
    if qt == 1 and e.k ~= "wait" then joy(e.k, true)
    elseif qt == 4 and e.k ~= "wait" then joy(e.k, false)
    elseif qt >= e.gap then qt, qi = 0, qi + 1 end
    return false
end
local function down_to(r) enq("P1 Down", r - ROW0) end

local steps = {
    function()
        expect_mark(NHROWS, ROW0, "at start")
        begin("stepping the host list", false)
        enq("P1 Down", NHROWS)              -- one more than the list: a no-op
    end,
    function()
        expect_mark(NHROWS, ROW0 + NHROWS - 1, "after stepping down")
        enq("P1 Up", NHROWS)
    end,
    function()
        finish()
        expect_mark(NHROWS, ROW0, "after stepping back up")
        begin("entering the browser and SOAK/", true)
        enq("P1 Button 1", 1, 400)
    end,
    function()
        local r = find(function(n) return n == "SOAK/" end)
        if not r then print("FAIL: SOAK/ is not in the root listing") fails = fails + 1 return false end
        down_to(r)
        enq("P1 Button 1", 1, 400)
    end,
    function()
        finish()
        local r = find(function(n) return #n >= T_COLS - 1 end)
        if not r then print("FAIL: no name in SOAK/ long enough to scroll") fails = fails + 1 return false end
        begin("resting on a long name", true)
        down_to(r)
        enq("wait", 1, 300)                 -- the scroll fetches the whole name
    end,
    function()
        finish()
        begin("going back up to the hosts", true)
        enq("P1 Left", 1, 400)              -- up to the root
        enq("P1 Left", 1, 400)              -- and back to the host list
    end,
    function() finish() return false end,
}
local step = 0

_G._frametest = emu.add_machine_frame_notifier(function()
    waited = waited + 1
    if waited > 12000 then
        print("FAIL: timed out")
        fails, step = fails + 1, #steps
    end
    if waited < 400 or not pump() then return end
    step = step + 1
    if step > #steps or steps[step]() == false then
        print(fails == 0 and "frametest: PASS" or ("frametest: " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
