-- swaptest.lua -- a game booted from CONFIG starts as from power-on.
--
-- Boots SWAP_FILE from host 0 (the FujiNet's SD card) through the browser, then watches for
-- the swap and for the console's first read of the new image's reset vector. By then RAM
-- must be clear, but for the swap stub's own last bytes at $80: a game that reads RAM it never
-- set, as the Snow White prototype does, otherwise finds CONFIG's leftovers. A snapshot of the
-- running game follows. FH_SWAP and the stub's size come from SWAP_REG and STUB_END.

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local ROW0, NROWS = 2, 14
local FILE = (os.getenv("SWAP_FILE") or "snowwht.a26"):lower()
local SWAP_REG = tonumber(os.getenv("SWAP_REG") or "0x1dfe")
local STUB_END = tonumber(os.getenv("STUB_END") or "0x96")

local space, phase, waited, fails = nil, "boot", 0, 0
local swapped, checked = false, false

local function keys(row)
    local out = {}
    for col = 0, T_COLS - 1 do
        local plane, left, key = col // 2, (col % 2) == 0, 0
        for line = 0, 4 do
            local byte = space:readv_u8(T_BASE + plane*T_PLANE_LEN + row*T_CELL_H + line)
            local ink = left and ((byte >> 5) & 7) or ((byte >> 1) & 7)
            key = (key << 3) | ink
        end
        out[col] = key
    end
    return out
end
local function read_row(row)
    local codes, text = keys(row), ""
    for col = 0, T_COLS - 1 do text = text .. (font.glyph[codes[col]] or "?") end
    return text
end
local function dump(what)
    print("FAIL: " .. what .. "; the screen reads:")
    for row = 0, 20 do
        local text = read_row(row)
        if text:gsub("%s","") ~= "" then print(string.format("  row %2d %q", row, text)) end
    end
    fails = fails + 1
end
local function find(name)
    for row = ROW0, ROW0 + NROWS - 1 do
        if read_row(row):sub(2):gsub("%s+$",""):lower() == name then return row end
    end
end

local function joy(field, pressed)
    manager.machine.ioport.ports[":joyport1:joy:JOY"].fields[field]:set_value(pressed and 1 or 0)
end
local queue, qpos, qtick = {}, 1, 0
local function enq(...) for idx = 1, select("#", ...) do queue[#queue + 1] = select(idx, ...) end end
local function reset_q() queue, qpos, qtick = {}, 1, 0 end
local function pump()
    if qpos > #queue then return true end
    local key = queue[qpos].k
    qtick = qtick + 1
    if qtick == 1 then joy(key, true)
    elseif qtick == 5 then joy(key, false)
    elseif qtick >= 9 then qtick, qpos = 0, qpos+1 end
    return false
end

-- The RAM the booted game finds, read before its first instruction.
local function check_ram()
    local dirty = {}
    for addr = STUB_END, 0xFF do
        local byte = space:read_u8(addr)
        if byte ~= 0 then dirty[#dirty+1] = string.format("$%02X=%02X", addr, byte) end
    end
    if #dirty == 0 then
        print(string.format("PASS: RAM $%02X-$FF is clear when the game's reset vector is read",
                            STUB_END))
    else
        print("FAIL: RAM the game can read still holds CONFIG's bytes: " .. table.concat(dirty, " "))
        fails = fails + 1
    end
end

local function install_taps()
    local mem = manager.machine.devices[":maincpu"].spaces["program"]
    _G._swaptap = mem:install_write_tap(SWAP_REG, SWAP_REG, "swaptest_swap",
        function(offset, data) swapped = true return data end)
    _G._vectap = mem:install_read_tap(0x1ffc, 0x1ffc, "swaptest_vector",
        function(offset, data)
            if swapped and not checked then checked = true check_ram() end
            return data
        end)
end

_G._swaptest = emu.add_machine_frame_notifier(function()
    space = space or manager.machine.devices[":maincpu"].spaces["program"]
    waited = waited + 1
    if waited > 20000 then dump("timed out in phase " .. phase) manager.machine:exit() return end

    if phase == "boot" then
        if waited > 300 then
            install_taps()
            reset_q(); enq({k="P1 Button 1"})       -- mount host 0
            phase = "root"
        end

    elseif phase == "root" then
        if pump() and waited > 700 then
            local row = find(FILE)
            if not row then dump(FILE .. " is not in the root listing") phase = "done"
            else
                reset_q()
                for step = ROW0, row - 1 do enq({k="P1 Down"}) end
                enq({k="P1 Button 1"})
                phase, waited = "booting", 0
            end
        end

    elseif phase == "booting" then
        pump()
        if checked then phase, waited = "running", 0 end
        if waited > 3000 then dump("the image never booted") phase = "done" end

    elseif phase == "running" then
        if waited == 600 then manager.machine.video:snapshot() end
        if waited > 615 then phase = "done" end

    elseif phase == "done" then
        print(fails == 0 and "swaptest: PASS" or ("swaptest: " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
