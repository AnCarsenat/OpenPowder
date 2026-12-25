-- The reload button empties a simulation that started empty, which can be undone. The shortcut does nothing
-- then, like in the official game. See reload.input.
local last
evt.register(evt.tick, function()
	local count = 0
	for _ in sim.parts() do count = count + 1 end
	local line = string.format("parts=%d wall=%d size=%dx%d", count, sim.wallMap(50, 50), sim.worldSize())
	if line ~= last then
		io.stdout:write(line, "\n")
		io.stdout:flush()
		last = line
	end
end)
sim.paused(true)
sim.worldSize(1020, 640)
sim.partCreate(-1, 100, 100, elem.DEFAULT_PT_DMND)
sim.wallMap(50, 50, 8)
