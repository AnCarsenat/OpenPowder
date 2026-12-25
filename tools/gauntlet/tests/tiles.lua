-- A big world with a lot of empty space; prints a hash of the whole state regularly.
local scene = os.getenv("T_SCENE")
local w, h = 1836, 1152
sim.ensureDeterminism(true)
sim.worldSize(w, h)
sim.randomSeed(1, 2, 3, 4)
sim.ambientHeatSim(scene ~= "calm")
sim.waterEqualization(1)
local seed = 7
local function rnd(n)
	seed = (seed * 1103515245 + 12345) % 2147483648
	return math.floor(seed / 65536) % n
end
if scene == "every" then
	sim.newtonianGravity(true)
	sim.edgeMode(2)
	for i = 1, 255 do
		local ok, name = pcall(elem.property, i, "Name")
		if ok and name and i ~= elem.DEFAULT_PT_BHOL and i ~= elem.DEFAULT_PT_SING then
			for _ = 1, 2 do
				local x, y = rnd(w - 40) + 8, rnd(h - 40) + 8
				for dx = 0, 13 do
					for dy = 0, 13 do
						sim.partCreate(-1, x + dx, y + dy, i)
					end
				end
			end
		end
	end
	for _ = 1, 60 do
		sim.wallMap(rnd(w / 4 - 4), rnd(h / 4 - 4), 3, 1, rnd(15) + 1)
	end
else
	-- wind spreads from here to the rest of the world
	sim.createBox(900, 500, 940, 540, elem.DEFAULT_PT_WATR)
	sim.createBox(1000, 500, 1040, 540, elem.DEFAULT_PT_FIRE)
	sim.pressure(100, 200, 30)
	sim.wallMap(120, 200, 1, 9, 8)
	sim.wallMap(300, 100, 3, 3, 5) -- fan
	sim.createBox(40, 1000, 60, 1020, elem.DEFAULT_PT_DUST)
end
sim.physicsFixes(scene == "warm")
sim.paused(true)
local done = false
evt.register(evt.tick, function()
	if done then return end
	done = true
	for f = 1, 120 do
		sim.updateUpTo()
		if f <= 5 or f % 10 == 0 then
			io.stdout:write(string.format("f=%d h=%d\n", f, sim.hash()))
			io.stdout:flush()
		end
		if f == 80 and scene == "calm" then -- something new far from everything else
			sim.pressure(400, 30, 3)
			sim.partCreate(-1, 1700, 60, elem.DEFAULT_PT_WATR)
		end
	end
	os.exit(0)
end)
