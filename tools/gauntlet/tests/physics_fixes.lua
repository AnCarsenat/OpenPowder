-- What the physicsFixes option changes, off and then on.
local function P(...) io.stdout:write("fix ", string.format(...), "\n") io.stdout:flush() end
local E = function(name) return elem["DEFAULT_PT_" .. name] end
local function count(name)
	local n = 0
	for i in sim.parts() do if sim.partProperty(i, "type") == E(name) then n = n + 1 end end
	return n
end
sim.randomSeed(1, 2, 3, 4)
tpt.setfpscap(2)
local tests = {
	{ "ELEC reacts once", 1, function()
		sim.partCreate(-1, 99, 100, E"PROT") sim.partCreate(-1, 101, 100, E"PROT")
		sim.partCreate(-1, 100, 100, E"ELEC")
		for i in sim.parts() do sim.partProperty(i, "vx", 0) sim.partProperty(i, "vy", 0) end
	end, function() return "H2=" .. count"H2" end },
	{ "FRAY range", 1, function()
		sim.gravityMode(1)
		for y, distance in pairs({ [100] = 5, [150] = 6 }) do
			sim.partProperty(sim.partCreate(-1, 100, y, E"FRAY"), "tmp", 5)
			sim.partCreate(-1, 99, y, E"METL") sim.partCreate(-1, 99, y, E"SPRK")
			sim.partCreate(-1, 100 + distance, y, E"DUST")
		end
	end, function()
		local n = 0
		for i in sim.parts() do if sim.partProperty(i, "type") == E"DUST" and math.abs(sim.partProperty(i, "vx")) > 0.05 then n = n + 1 end end
		return "pushed=" .. n
	end },
	{ "GRVT adds up", 1, function()
		sim.newtonianGravity(true)
		for x = 100, 101 do
			local i = sim.partCreate(-1, x, 100, E"GRVT")
			sim.partProperty(i, "tmp", 50) sim.partProperty(i, "vx", 0) sim.partProperty(i, "vy", 0)
		end
	end, function() return string.format("mass=%.4g", sim.gravityMass(25, 25)) end },
	{ "LITH is used up", 700, function()
		sim.newtonianGravity(false)
		sim.gravityMode(0)
		sim.createWallBox(80, 170, 180, 174, 8) sim.createWallBox(80, 60, 84, 174, 8) sim.createWallBox(176, 60, 180, 174, 8)
		sim.createBox(88, 120, 170, 165, E"WATR")
		sim.createBox(120, 100, 129, 109, E"LITH")
	end, function() return "gone=" .. tostring(count"LITH" == 0) end },
	{ "water spreads, a tank does not empty itself through its waterfall", 300, function()
		sim.gravityMode(0)
		sim.edgeMode(1)
		sim.waterEqualization(1)
		sim.createBox(100, 100, 103, 250, E"DMND") sim.createBox(400, 100, 403, 250, E"DMND")
		sim.createBox(100, 250, 240, 253, E"DMND") sim.createBox(262, 250, 403, 253, E"DMND")
		sim.createBox(104, 110, 399, 249, E"WATR")
	end, function()
		local tank, columns = 0, {} -- how high the water on the ground is, away from the waterfall
		for i in sim.parts() do
			local x, y = sim.partPosition(i)
			x, y = math.floor(x + 0.5), math.floor(y + 0.5)
			if sim.partProperty(i, "type") == E"WATR" then
				if y < 250 then tank = tank + 1
				elseif x < 180 or x > 320 then columns[x] = (columns[x] or 0) + 1 end
			end
		end
		local least, most = 1000, 0
		for x = 10, 600 do
			if x < 180 or x > 320 then least = math.min(least, columns[x] or 0) most = math.max(most, columns[x] or 0) end
		end
		return string.format("half left=%s flat=%s", tostring(tank > 0.5 * 296 * 140), tostring(most - least <= 4))
	end },
	{ "ball stays round without down", 200, function()
		sim.gravityMode(2)
		sim.waterEqualization(1)
		sim.createBox(200, 100, 350, 250, E"WATR")
	end, function()
		local x1, y1, x2, y2 = 612, 384, 0, 0
		for i in sim.parts() do
			local x, y = sim.partPosition(i)
			x1, y1, x2, y2 = math.min(x1, x), math.min(y1, y), math.max(x2, x), math.max(y2, y)
		end
		return "round=" .. tostring(math.abs((x2 - x1) - (y2 - y1)) < 0.1 * (x2 - x1))
	end },
	{ "oil stays on water", 200, function()
		sim.waterEqualization(1)
		sim.createBox(100, 150, 103, 350, E"DMND") sim.createBox(400, 150, 403, 350, E"DMND") sim.createBox(100, 350, 403, 353, E"DMND")
		sim.createBox(104, 250, 399, 349, E"WATR") sim.createBox(104, 200, 399, 249, E"OIL")
		for i in sim.parts() do
			local x, y = sim.partPosition(i)
			if x > 200 and x < 216 and y > 330 and y < 346 then sim.partKill(i) end
		end
	end, function()
		local deep = 0
		for i in sim.parts() do
			local _, y = sim.partPosition(i)
			if sim.partProperty(i, "type") == E"OIL" and y > 270 then deep = deep + 1 end
		end
		return "deep oil=" .. deep
	end },
	{ "connected tanks level out", 700, function()
		sim.waterEqualization(1)
		local function box(x1, y1, x2, y2) sim.createBox(x1, y1, x2, y2, E"DMND") end
		box(96, 140, 99, 254) box(200, 140, 203, 254) box(96, 251, 203, 254) box(148, 140, 151, 240)
		sim.createBox(100, 170, 147, 250, E"WATR")
	end, function()
		local left, right = 0, 0
		for i in sim.parts() do
			local x = sim.partPosition(i)
			if sim.partProperty(i, "type") == E"WATR" then
				if x < 148 then left = left + 1 elseif x > 151 then right = right + 1 end
			end
		end
		return "level=" .. tostring(math.abs(left - right) < 0.1 * (left + right))
	end },
}
local fixes, current, frame = false, 1, 0
local function start()
	sim.clearSim() sim.airMode(4) sim.waterEqualization(0) sim.gravityMode(0) sim.edgeMode(0)
	sim.physicsFixes(fixes)
	frame = 0
	tests[current][3]()
end
evt.register(evt.aftersim, function()
	frame = frame + 1
	local test = tests[current]
	if test and frame == test[2] then P("%s, option %s: %s", test[1], fixes and "on" or "off", test[4]()) end
end)
start()
evt.register(evt.tick, function()
	if frame < tests[current][2] then return end
	current = current + 1
	if not tests[current] then
		if fixes then
			sim.clearSim() sim.physicsFixes(true)
			sim.partCreate(-1, 100, 100, E"DMND")
			P("done") os.exit(0)
		end
		fixes, current = true, 1
	end
	start()
end)
