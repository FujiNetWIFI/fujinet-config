-- lobbytest.lua -- the GAME LOBBY row claims a host slot and boots from it.
--
-- The lobby is not a new mechanism: it is a ROM on a particular TNFS host,
-- reached by finding that host among the eight slots -- or putting it in the
-- last one if it is not there yet -- and then mounting and booting exactly
-- the way the browser does.
--
-- Checked here: the row is drawn under the slots, FIRE on it reaches the boot
-- screen, and the lobby boots. Once it runs, this sends no more input, so a
-- claimed slot stays claimed: check [Host8] in the FujiNet's fnconfig.ini.
-- If the lobby fails before the boot, the slot is checked and put back here.

package.path = (os.getenv("A2600_EMU") or ".") .. "/?.lua;" .. package.path
local font = require("vcsfont")

local T_BASE, T_PLANE_LEN, T_CELL_H, T_COLS = 0x1800, 0x80, 6, 12
local ROW0, SLOT, NHOSTS = 2, 7, 8
local SLOTROW = ROW0 + SLOT
local LBROW, HINTROW = ROW0 + NHOSTS, ROW0 + NHOSTS + 2

local sp, phase, waited, fails, original = nil, "boot", 0, 0, nil
local sawboot = false

local function keys(row)
    local out = {}
    for col = 0, T_COLS - 1 do
        local plane, left, k = col // 2, (col % 2) == 0, 0
        for line = 0, 4 do
            local b = sp:readv_u8(T_BASE + plane*T_PLANE_LEN + row*T_CELL_H + line)
            local ink = left and ((b >> 5) & 7) or ((b >> 1) & 7)
            k = (k << 3) | ink
        end
        out[col] = k
    end
    return out
end
local function read_row(r)
    local kk, s = keys(r), ""
    for c = 0, T_COLS - 1 do s = s .. (font.glyph[kk[c]] or "?") end
    return s
end
local function name_at(r) return read_row(r):sub(2):gsub("%s+$", "") end
-- Compare a row against `want` by glyph form: at 3x5 'O' and '0' are one picture.
local function row_is(r, want)
    local kk = keys(r)
    for c = 0, T_COLS - 1 do
        local ch = c < #want and want:sub(c + 1, c + 1) or " "
        if kk[c] ~= (font.key[ch] or font.key["?"]) then return false end
    end
    return true
end
local function show()
    for r = 0, 20 do
        local s = read_row(r)
        if s:gsub("%s","") ~= "" then print(string.format("  row %2d %q", r, s)) end
    end
end
local function dump(what)
    print("FAIL: " .. what .. "; the screen reads:")
    for r = 0, 20 do
        local s = read_row(r)
        if s:gsub("%s","") ~= "" then print(string.format("  row %2d %q", r, s)) end
    end
    fails = fails + 1
end

local function switch(f,on) manager.machine.ioport.ports[":SWB"].fields[f]:set_value(on and 1 or 0) end
local function joy(f,on) manager.machine.ioport.ports[":joyport1:joy:JOY"].fields[f]:set_value(on and 1 or 0) end
local q, qi, qt = {}, 1, 0
local function enq(...) for _,v in ipairs({...}) do q[#q+1]=v end end
local function reset_q() q, qi, qt = {}, 1, 0 end
local function pump()
    if qi > #q then return true end
    local k = q[qi].k
    qt = qt + 1
    if qt == 1 then if k=="sel" then switch("Select Game",true) else joy(k,true) end
    elseif qt == 5 then if k=="sel" then switch("Select Game",false) else joy(k,false) end
    elseif qt >= 9 then qt, qi = 0, qi+1 end
    return false
end
local function menu_pick(n)
    enq({k="sel"})
    for _ = 1, n do enq({k="P1 Down"}) end
    enq({k="P1 Button 1"})
end
local function type_char(ch)
    local i = ch - 32
    local row, col = i // 12, i % 12
    for _ = 1, row do enq({k="P1 Down"}) end
    for _ = 1, col do enq({k="P1 Right"}) end
    enq({k="P1 Button 1"})
    for _ = 1, col do enq({k="P1 Left"}) end
    for _ = 1, row do enq({k="P1 Up"}) end
end
local function set_name(text)
    reset_q()
    for _ = 1, 8 do enq({k="P1 Up"}) end
    for _ = 1, SLOT do enq({k="P1 Down"}) end
    menu_pick(1)                                   -- RENAME
    menu_pick(2)                                   -- CLEAR
    for i = 1, #text do type_char(string.byte(text, i)) end
    menu_pick(0)                                   -- ACCEPT
end

_G._lobbytest = emu.add_machine_frame_notifier(function()
    sp = sp or manager.machine.devices[":maincpu"].spaces["program"]
    waited = waited + 1
    if waited > 30000 then dump("timed out in phase " .. phase) manager.machine:exit() return end

    if phase == "boot" then
        if waited > 400 then
            original = name_at(SLOTROW)
            print("slot " .. SLOT .. " starts as " .. string.format("%q", original))
            if not row_is(LBROW, " GAME LOBBY") then
                dump("row " .. LBROW .. " is not ' GAME LOBBY'")
            elseif not row_is(HINTROW - 1, "") or not row_is(HINTROW, "SEL=MENU") then
                dump("the hint is not on row " .. HINTROW .. " under a blank row")
            else
                print("PASS: GAME LOBBY is drawn under the slots")
            end
            reset_q()
            for _ = 1, NHOSTS do enq({k="P1 Up"}) end
            for _ = 1, NHOSTS + 2 do enq({k="P1 Down"}) end  -- two past: it stops
            phase, waited = "onrow", 0
        end

    elseif phase == "onrow" then
        if pump() and waited > 60 then
            if not row_is(LBROW, ">GAME LOBBY") then
                dump("the cursor did not stop on the GAME LOBBY row")
                phase = "done"
            else
                print("PASS: the cursor stops on GAME LOBBY")
                reset_q(); enq({k="P1 Button 1"})
                phase, waited = "lobby", 0
            end
        end

    elseif phase == "lobby" then
        -- No input from here on unless it lands back on the hosts screen.
        pump()
        local t = read_row(0)
        if t:find("BOOTING") then sawboot = true end
        if t:find("BOOT FAILED") then
            dump("the lobby ROM did not boot")
            phase = "done"
        elseif sawboot and waited > 1200 and not t:find("BOOTING") then
            print("PASS: the lobby booted; its screen reads:")
            show()
            print("      the slot claim is in the FujiNet's fnconfig.ini, not checked here")
            phase = "done"
        elseif waited > 3600 then
            phase, waited = "check", 0
        end

    elseif phase == "check" then
        if waited > 1 then
            -- No boot: the claim or the mount failed. Read the slot.
            if sawboot then
                dump("the boot screen never gave way to the lobby")
                phase = "done"
                return
            end
            print("NOTE: the lobby did not reach a boot (ec.tnfs.io may be unreachable)")
            if read_row(0):find("FN HOSTS") then
                local now = name_at(SLOTROW)
                if now:upper():find("EC.TNFS.IO") then
                    print("PASS: the lobby claimed slot " .. SLOT
                          .. " for ec.tnfs.io")
                elseif original:upper():find("EC.TNFS.IO") then
                    print("PASS: ec.tnfs.io was already in the slots; nothing "
                          .. "was claimed")
                else
                    dump("slot " .. SLOT .. " reads " .. string.format("%q", now)
                         .. " -- the host was neither found nor claimed")
                end
                phase = "restore"
            else
                -- Whatever is running, keys are not for it.
                dump("not back on the hosts screen; the slot is not restored")
                phase = "done"
            end
        end

    elseif phase == "restore" then
        if original and original ~= "" and not original:find("EMPTY") then
            set_name(original)
        else
            set_name("")
        end
        phase, waited = "restored", 0

    elseif phase == "restored" then
        if pump() and waited > 600 then
            local now = name_at(SLOTROW)
            if now == original then
                print("PASS: slot " .. SLOT .. " restored to "
                      .. string.format("%q", now))
            else
                dump("could not restore slot " .. SLOT .. ": it reads "
                     .. string.format("%q", now) .. ", was "
                     .. string.format("%q", original))
            end
            phase = "done"
        end

    elseif phase == "done" then
        print(fails == 0 and "lobbytest: PASS" or ("lobbytest: " .. fails .. " failures"))
        manager.machine:exit()
    end
end)
