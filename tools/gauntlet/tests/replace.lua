-- See replace.input. There is gold on the left and diamond on the right.
sim.paused(true)
tpt.brushx, tpt.brushy = 3, 3
for x = 100, 199 do for y = 100, 149 do sim.partCreate(-1, x, y, x < 150 and elem.DEFAULT_PT_GOLD or elem.DEFAULT_PT_DMND) end end
local last
evt.register(evt.tick, function()
	local count = { GOLD = 0, DMND = 0, DUST = 0 }
	for i in sim.parts() do
		local name = elem.property(sim.partProperty(i, "type"), "Name")
		count[name] = (count[name] or 0) + 1
	end
	local line = string.format("selected=%s left=%s mode=%d gold=%d diamond=%d dust=%d", tpt.selectedreplace, tpt.selectedl, sim.replaceModeFlags(), count.GOLD, count.DMND, count.DUST)
	if line ~= last then
		io.stdout:write(line, "\n")
		io.stdout:flush()
		last = line
	end
end)
