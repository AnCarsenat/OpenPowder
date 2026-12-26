-- See move.input, where the tool is found by its name, which is also that of a kind of LIFE. Sand, water and gold under one brush, and a wall further down on the right. Prints where each of them is.
sim.paused(true)
tpt.brushx, tpt.brushy = 15, 15
local names = { [elem.DEFAULT_PT_SAND] = "sand", [elem.DEFAULT_PT_WATR] = "water", [elem.DEFAULT_PT_GOLD] = "gold", [elem.DEFAULT_PT_DUST] = "dust" }
for y = 95, 105 do
	for x = 90, 109 do
		sim.partCreate(-1, x, y, x < 97 and elem.DEFAULT_PT_SAND or x < 104 and elem.DEFAULT_PT_WATR or elem.DEFAULT_PT_GOLD)
	end
end
-- on the way up, dust that is not held is in the way
for y = 60, 79 do for x = 85, 95 do sim.partCreate(-1, x, y, elem.DEFAULT_PT_DUST) end end
for y = 0, 95 do sim.wallMap(75, y, 8) end
local last
evt.register(evt.tick, function()
	local count, box = {}, {}
	for i in sim.parts() do
		local name = names[sim.partProperty(i, "type")]
		if name then
			local x, y = sim.partPosition(i)
			x, y = math.floor(x + 0.5), math.floor(y + 0.5)
			local b = box[name] or { x, y, x, y }
			box[name] = { math.min(b[1], x), math.min(b[2], y), math.max(b[3], x), math.max(b[4], y) }
			count[name] = (count[name] or 0) + 1
		end
	end
	local line = {}
	for _, name in ipairs({ "gold", "sand", "water", "dust" }) do
		table.insert(line, string.format("%s=%d [%s]", name, count[name] or 0, table.concat(box[name] or {}, ",")))
	end
	line = tpt.selectedl .. " " .. table.concat(line, " ")
	if line ~= last then
		io.stdout:write(line, "\n")
		io.stdout:flush()
		last = line
	end
end)
