local LOG_PATH = os.getenv("TAS_LOG") or "tas_log.txt"
local LAST_FRAME = tonumber(os.getenv("TAS_LAST_FRAME") or "0")

local out = assert(io.open(LOG_PATH, "w"))

local function byte(address) return memory.read_u8(address, "WRAM") end
local function word(address) return memory.read_u16_le(address, "WRAM") end
local function at(address, action) event.onmemoryexecute(action, address) end

local function pad()
  return byte(0x1F63) == 0 and word(0x00A8) or 0
end

at(0x008000, function() out:write("R\n") end)
at(0x7E2027, function() out:write(string.format("N %d\n", byte(0x09CE) + byte(0x09D0))) end)
at(0x7E248F, function() out:write(string.format("I %d\n", byte(0x09CE))) end)
at(0x7E25C2, function() out:write(string.format("P %04X\n", pad())) end)
at(0x008105, function()
  out:write(string.format("S %04X %02X %02X%02X%02X%02X %04X %04X\n", word(0x09D6), byte(0x1FAD),
    byte(0x00D0), byte(0x00D1), byte(0x00D2), byte(0x00D3), word(0x09DD), word(0x09E0)))
end)
at(0x008186, function() out:write("C\n") end)
at(0x00818C, function() out:write("Y\n") end)

client.speedmode(6400)
client.invisibleemulation(true)

while true do
  local frame = emu.framecount()
  out:write(string.format("F %d\n", frame))
  if frame % 1000 == 0 then out:flush() end
  if LAST_FRAME > 0 and frame >= LAST_FRAME then
    out:close()
    client.exit()
    return
  end
  emu.frameadvance()
end
