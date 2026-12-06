-- wififailtest.lua -- a stored network that never comes up.
--
-- fujinet-pc always reports itself associated, so every GET_WIFISTATUS reply
-- is read back as 6 (disconnected) instead. The reply is recognised by CFTMPA,
-- which holds the step number of the transaction in flight: 4 is CWSTAT's.
-- Nothing is sent to the FujiNet that changes it.
--
-- Needs an SSID stored in the FujiNet, so a cold start goes to CONNECTING.
-- Then, by WFMODE:
--   (unset)  20 polls give WIFI FAILED, which must go on to a fresh scan
--   conn     SELECT on CONNECTING must skip to the hosts
--   fail     SELECT on WIFI FAILED must skip to the hosts

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local FNRPLY, CFTMPA, STEPWS, WFOFF = 0x1B00, 0x8C, 4, 6
local mode = os.getenv("WFMODE") or "rescan"

local sp = manager.machine.devices[":maincpu"].spaces["program"]
local phase, waited, since, fails = "conn", 0, 0, 0
local fake, step = true, 0

_G._wf_step = sp:install_write_tap(CFTMPA, CFTMPA, "cftmpa", function(_, data)
    step = data
end)
_G._wf_reply = sp:install_read_tap(FNRPLY, FNRPLY, "wifistatus", function(_, data)
    if fake and step == STEPWS then return WFOFF end
end)

local function read_row(row)
    local s = ""
    for col = 0, T_COLS - 1 do
        local plane, left, k = col // 2, (col % 2) == 0, 0
        for line = 0, 4 do
            local b = sp:readv_u8(T_BASE + plane*T_PLANE_LEN + row*T_CELL_H + line)
            k = (k << 3) | (left and ((b >> 5) & 7) or ((b >> 1) & 7))
        end
        s = s .. (font.glyph[k] or "?")
    end
    return s
end
local function dump(what)
    print("FAIL: " .. what .. "; the screen reads:")
    for r = 0, 20 do
        local s = read_row(r)
        if s:gsub("%s", "") ~= "" then print(string.format("  row %2d %q", r, s)) end
    end
    fails = fails + 1
end

-- SELECT held for four frames.
local press = 0
local function select_switch(on)
    manager.machine.ioport.ports[":SWB"].fields["Select Game"]:set_value(on and 1 or 0)
end

local function title(s) return read_row(0):find(s, 1, true) ~= nil end

-- Wait up to LIMIT frames in this phase for the title S; nil while waiting.
local function await(s, limit)
    if title(s) then return true end
    if since > limit then return false end
end

local function go(p) phase, since = p, 0 end

local function skip_from(where)
    print("PASS: " .. where)
    select_switch(true)
    press = 4
    go("skipped")
end

_G._wififailtest = emu.add_machine_frame_notifier(function()
    waited, since = waited + 1, since + 1
    if press > 0 then
        press = press - 1
        if press == 0 then select_switch(false) end
    end

    if phase == "conn" then
        local r = await("CONNECTING", 900)
        if r == false then dump("a stored network did not reach CONNECTING"); go("done")
        elseif r then
            local what = "a stored network that is down shows CONNECTING"
            if mode == "conn" then skip_from(what) else print("PASS: " .. what); go("fail") end
        end

    elseif phase == "fail" then
        local r = await("WIFI FAILED", 20 * 121 + 300)
        if r == false then dump("CONNECTING never gave up"); go("done")
        elseif r then
            local what = "WIFI FAILED after " .. since .. " frames"
            if mode == "fail" then skip_from(what) else print("PASS: " .. what); go("rescan") end
        end

    elseif phase == "rescan" then
        local r = await("PICK NET", 600)
        if r == false then dump("WIFI FAILED did not go on to a scan"); go("done")
        elseif r then
            print("PASS: WIFI FAILED scanned again after " .. since .. " frames")
            fake = false
            go("done")
        end

    elseif phase == "skipped" then
        local r = await("FN HOSTS", 300)
        if r == false then dump("SELECT did not skip to the hosts"); go("done")
        elseif r then
            print("PASS: SELECT skipped to the hosts")
            fake = false
            go("done")
        end

    elseif phase == "done" then
        print(fails == 0 and ("wififailtest " .. mode .. ": PASS")
              or ("wififailtest " .. mode .. ": " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
