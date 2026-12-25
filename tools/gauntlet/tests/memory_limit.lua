-- With a limit of 100 MB, 1020x640 fits and 6000x4000 does not.
sim.partCreate(-1, 100, 100, elem.DEFAULT_PT_DMND)
local function size() return string.format("%dx%d", sim.worldSize()) end
sim.worldSize(1020, 640)
local before = size()
sim.worldSize(6000, 4000)
io.stdout:write(string.format("limit %s %s parts=%d\n", before, size(), sim.partID(100, 100) and 1 or 0))
io.stdout:flush()
os.exit(0)
