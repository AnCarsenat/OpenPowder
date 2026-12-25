-- Water that is falling when the world changes size has to go on falling, to the new bottom.
local function P(...) io.stdout:write(string.format(...), "\n") io.stdout:flush() end
local function check(name, ok) P("%s %s", ok and "PASS" or "FAIL", name) end
local solid = os.getenv("T_EDGE") == "1"
sim.edgeMode(solid and 1 or 0)
sim.createBox(200, 300, 240, 320, elem.DEFAULT_PT_WATR)
local function state()
	local t, lowest, count = {}, 0, 0
	for i in sim.parts() do
		local x, y = sim.partPosition(i)
		t[#t + 1] = string.format("%.9g %.9g %.9g %.9g %.9g", x, y, sim.partProperty(i, "vx"), sim.partProperty(i, "vy"), sim.partProperty(i, "temp"))
		lowest = math.max(lowest, y)
		count = count + 1
	end
	table.sort(t)
	return table.concat(t, "\n"), lowest, count
end
local frame, step, count = 0, 0, 0
evt.register(evt.aftersim, function() frame = frame + 1 end)
evt.register(evt.tick, function()
	if step == 0 and frame >= 9 then
		step = 1
		local before, _, n = state()
		count = n
		sim.worldSize(true)
		check("moving particles are not changed", state() == before)
		check("old edge is gone", sim.wallMap(50, 95) == 0 and sim.wallMap(152, 50) == 0)
		check("new edge", (sim.wallMap(50, 159) ~= 0) == solid and (sim.wallMap(254, 50) ~= 0) == solid)
	elseif step == 1 and frame >= 700 then
		local _, lowest, n = state()
		if solid then
			check("fell to the new bottom " .. lowest, lowest > 630)
			check("nothing lost", n == count)
		else
			check("fell out of the new bottom", n == 0)
		end
		sim.createBox(200, 300, 240, 320, elem.DEFAULT_PT_WATR)
		sim.createBox(700, 500, 710, 510, elem.DEFAULT_PT_WATR)
		sim.worldSize(false)
		local _, lowest, n = state()
		check("the rest is cut off", n == 41 * 21 and lowest <= 383)
		check("edge after shrinking", (sim.wallMap(50, 95) ~= 0) == solid)
		sim.historyRestore()
		check("undo", sim.worldSize() == 1020)
		P("PASS ran")
		os.exit(0)
	end
end)
