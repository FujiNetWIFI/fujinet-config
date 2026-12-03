-- frametest.lua -- every frame is 262 lines and every picture starts on line 40.
--
-- Work that outlasts the vertical blank delays the picture, and the screen
-- jumps: the frame is longer and the text starts lower. Nothing on the planes
-- shows it, so this times the program's own VSYNC and VBLANK writes, steps the
-- cursor down and up the host list, and checks that the '>' went with it.

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local ROW0, NROWS = 2, 9                -- eight slots and the lobby row
local LINES, PICTURE = 262, 40
local LINE = 76 / 1193182               -- seconds per scanline, NTSC

local sp = manager.machine.devices[":maincpu"].spaces["program"]
local phase, waited, fails = "boot", 0, 0
local checking, frames, bad = false, 0, 0
local last

local function now() return manager.machine.time:as_double() end
local function report(what)
    bad = bad + 1
    if bad <= 10 then print("FAIL: " .. what) end
end

_G._ft_vsync = sp:install_write_tap(0x00, 0x00, "vsync", function(_, data)
    if (data & 0x02) == 0 then return end
    local t = now()
    if last and checking then
        local lines = math.floor((t - last) / LINE + 0.5)
        frames = frames + 1
        if lines ~= LINES then report(string.format("a %d-line frame", lines)) end
    end
    last = t
end)

_G._ft_vblank = sp:install_write_tap(0x01, 0x01, "vblank", function(_, data)
    if (data & 0x02) ~= 0 or not last or not checking then return end
    local line = math.floor((now() - last) / LINE + 0.5)
    if line ~= PICTURE then report(string.format("a picture starting on line %d", line)) end
end)

local function gutter(row)
    local plane, k = 0, 0
    for line = 0, 4 do
        local b = sp:readv_u8(T_BASE + plane * T_PLANE_LEN + row * T_CELL_H + line)
        k = (k << 3) | ((b >> 5) & 7)
    end
    return font.glyph[k] or "?"
end
local function marked()
    local rows = {}
    for r = ROW0, ROW0 + NROWS - 1 do
        if gutter(r) == ">" then rows[#rows + 1] = r end
    end
    return rows
end
local function expect_mark(row, where)
    local rows = marked()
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
local function enq(k, n) for _ = 1, n do q[#q + 1] = k end end
local function pump()
    if qi > #q then return true end
    qt = qt + 1
    if qt == 1 then joy(q[qi], true)
    elseif qt == 4 then joy(q[qi], false)
    elseif qt >= 12 then qt, qi = 0, qi + 1 end
    return false
end

_G._frametest = emu.add_machine_frame_notifier(function()
    waited = waited + 1
    if waited > 6000 then print("FAIL: timed out in phase " .. phase) fails = fails + 1 phase = "done" end

    if phase == "boot" then
        if waited > 400 then
            expect_mark(ROW0, "at start")
            checking = true
            enq("P1 Down", NROWS)       -- one more than the list: a no-op
            phase = "down"
        end
    elseif phase == "down" then
        if pump() then
            expect_mark(ROW0 + NROWS - 1, "after stepping down")
            q, qi, qt = {}, 1, 0
            enq("P1 Up", NROWS)
            phase = "up"
        end
    elseif phase == "up" then
        if pump() then
            expect_mark(ROW0, "after stepping back up")
            checking = false
            if bad == 0 then
                print(string.format("PASS: %d frames stepping the host list, all %d lines, pictures on line %d",
                                    frames, LINES, PICTURE))
            else
                print(string.format("FAIL: %d late frames or pictures in %d frames", bad, frames))
                fails = fails + 1
            end
            phase = "done"
        end
    elseif phase == "done" then
        print(fails == 0 and "frametest: PASS" or ("frametest: " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
