-- k36.lua -- text rows on the 36-column kernel, for the harnesses.
--
-- The kernel's glyphs are code operands, so there are no planes to decode. The
-- MAME device mirrors the cartridge's text into its k36text share: rows * cols
-- characters, then a colour per row, then the selection bar's row. Rows come
-- back upper-cased, as the planes' font folded them, so the harnesses' names
-- compare as they did.

local K36 = { COLS = 36, ROWS = 14 }
local share

local function get()
    if not share then
        for tag, found in pairs(manager.machine.memory.shares) do
            if tag:find("k36text") then share = found end
        end
    end
    return share
end

function K36.row(row)
    local text, chars = get(), {}
    if not text then return string.rep("?", K36.COLS) end
    if row >= K36.ROWS then return string.rep(" ", K36.COLS) end
    for col = 0, K36.COLS - 1 do
        chars[#chars + 1] = string.char(text:read_u8(row * K36.COLS + col))
    end
    return table.concat(chars):upper()
end

function K36.colour(row) return get():read_u8(K36.ROWS * K36.COLS + row) end
function K36.bar() return get():read_u8(K36.ROWS * K36.COLS + K36.ROWS) end

return K36
