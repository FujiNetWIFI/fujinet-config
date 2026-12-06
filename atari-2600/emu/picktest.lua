-- picktest.lua -- a host picked right after WiFi setup opens its own root (#416).
--
-- SET_SSID leaves path buffer 1 selected with the SSID still in buffer 0, and the browser
-- opens buffer 0. So this joins a network (fujinet-pc's are made up, and this is its own
-- copy, so nothing real is reconfigured), comes back to the hosts and picks host 0, the SD
-- card, which must list PICK_FILE rather than fail with E02.

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local ROW0, NROWS = 2, 14
local FILE = (os.getenv("PICK_FILE") or "vcsgame.bin"):lower()

local space, phase, waited, fails = nil, "boot", 0, 0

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
local function listed(name)
    for row = ROW0, ROW0 + NROWS - 1 do
        if read_row(row):sub(2):gsub("%s+$",""):lower() == name then return row end
    end
end

local function switch(field, pressed)
    manager.machine.ioport.ports[":SWB"].fields[field]:set_value(pressed and 1 or 0)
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
    if qtick == 1 then if key == "sel" then switch("Select Game", true) else joy(key, true) end
    elseif qtick == 5 then if key == "sel" then switch("Select Game", false) else joy(key, false) end
    elseif qtick >= 9 then qtick, qpos = 0, qpos+1 end
    return false
end

_G._picktest = emu.add_machine_frame_notifier(function()
    space = space or manager.machine.devices[":maincpu"].spaces["program"]
    waited = waited + 1
    if waited > 12000 then dump("timed out in phase " .. phase) manager.machine:exit() return end

    if phase == "boot" then
        if waited > 300 then
            reset_q()
            enq({k="sel"}, {k="P1 Down"}, {k="P1 Down"}, {k="P1 Button 1"})   -- WIFI
            phase, waited = "scan", 0
        end

    elseif phase == "scan" then
        if pump() and waited > 300 then
            if not read_row(0):find("PICK NET") then
                dump("the WIFI menu item did not reach the scan list") phase = "done"
            else
                reset_q(); enq({k="P1 Button 1"})          -- the first network
                phase, waited = "password", 0
            end
        end

    elseif phase == "password" then
        if pump() and waited > 200 then
            reset_q(); enq({k="sel"}, {k="P1 Button 1"})   -- ACCEPT, an empty passphrase
            phase, waited = "joining", 0
        end

    elseif phase == "joining" then
        if pump() and read_row(0):find("FN HOSTS") then
            reset_q(); enq({k="P1 Button 1"})              -- host 0, the SD card
            phase, waited = "browse", 0
        elseif waited > 3000 then
            dump("joining the network never came back to the hosts") phase = "done"
        end

    elseif phase == "browse" then
        if pump() and waited > 600 then
            if listed(FILE) then
                print("PASS: the host picked after WiFi setup lists " .. FILE .. " at its root")
            else
                dump("the host picked after WiFi setup did not list its root")
            end
            phase = "done"
        end

    elseif phase == "done" then
        print(fails == 0 and "picktest: PASS" or ("picktest: " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
