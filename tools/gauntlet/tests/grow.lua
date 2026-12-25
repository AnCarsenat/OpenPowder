-- Building outside of the world makes it grow without changing what is in it, see grow.input.
local function P(...) io.stdout:write(string.format(...), "\n") io.stdout:flush() end
sim.paused(true)
tpt.brushx = 2
tpt.brushy = 2
sim.newtonianGravity(true)
sim.partCreate(-1, 300, 200, elem.DEFAULT_PT_STKM)
sim.createBox(320, 200, 324, 204, elem.DEFAULT_PT_SOAP)
sim.createBox(330, 200, 334, 204, elem.DEFAULT_PT_WATR)
for i in sim.parts() do
	local x, y = sim.partPosition(i)
	sim.partProperty(i, "x", x + 0.25)
	sim.partProperty(i, "vy", 0.123)
end
sim.pressure(80, 50, 7.5)
sim.wallMap(82, 52, 8)
local function state(old)
	local ids, dust = {}, 0
	for i in sim.parts() do
		if sim.partProperty(i, "type") == elem.DEFAULT_PT_DUST then
			dust = dust + 1
		else
			ids[i] = { sim.partPosition(i) }
			for _, name in ipairs({ "vx", "vy", "temp", "tmp", "tmp2", "ctype" }) do
				table.insert(ids[i], sim.partProperty(i, name))
			end
		end
	end
	return ids, dust
end
local first = state()
local function moved()
	local now, dust = state()
	local dx, dy
	for i, was in pairs(first) do
		if not now[i] then return "lost particle", dust end
		dx = dx or now[i][1] - was[1]
		dy = dy or now[i][2] - was[2]
		for k, v in ipairs(was) do
			if now[i][k] ~= v + (k == 1 and dx or k == 2 and dy or 0) then return "changed particle", dust end
		end
	end
	if sim.pressure(80 + dx / 4, 50 + dy / 4) ~= 7.5 or sim.wallMap(82 + dx / 4, 52 + dy / 4) ~= 8 then return "changed map", dust end
	return string.format("%g,%g", dx, dy), dust
end
local last
evt.register(evt.tick, function()
	if not last and tpt.mousex ~= 306 then return end
	local w, h = sim.worldSize()
	local s, ox, oy = ren.camera()
	local shift, dust = moved()
	local x, y = sim.adjustCoords(tpt.mousex, tpt.mousey)
	local l = string.format("size=%dx%d moved=%s dust=%d cam=%g,%g,%g mouse=%d,%d", w, h, shift, dust, s, ox, oy, x, y)
	if l ~= last then
		P("%s", l)
		last = l
	end
end)
