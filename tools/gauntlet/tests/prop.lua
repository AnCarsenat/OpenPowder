-- The property tool takes "vx 3; life 5" as well as a value for the property that is selected. See prop.input.
sim.paused(true)
local names = { "type", "life", "ctype", "vx", "vy", "temp", "tmp3" }
local id = sim.partCreate(-1, 300, 200, elem.DEFAULT_PT_DMND)
local neighbour = sim.partCreate(-1, 301, 200, elem.DEFAULT_PT_DMND)
local last
evt.register(evt.tick, function()
	local function values(i)
		local out = {}
		for _, name in ipairs(names) do
			table.insert(out, string.format("%s=%.5g", name, sim.partProperty(i, name) or -1))
		end
		return table.concat(out, " ")
	end
	local line = "prop " .. sim.partCount() .. " " .. values(id) .. string.format(" neighbour temp=%.5g vx=%.5g", sim.partProperty(neighbour, "temp"), sim.partProperty(neighbour, "vx"))
	if line ~= last then
		io.stdout:write(line, "\n")
		io.stdout:flush()
		last = line
	end
end)
