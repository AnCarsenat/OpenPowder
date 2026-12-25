-- With the option Physics fixes, stickmen walk over low edges, climb out of water, and keep their heads out of walls.
-- See stickman.input for the keys.
local E = function(name) return elem["DEFAULT_PT_" .. name] end
local floor = 300
local function fill(x1, y1, x2, y2, name)
	for x = x1, x2 do for y = y1, y2 do sim.partCreate(-1, x, y, E(name or "DMND")) end end
end
sim.paused(true)
fill(10, floor, 279, floor + 40)
for k = 0, 3 do fill(60 + k * 12, floor - 3, 62 + k * 12, floor - 1) end -- bumps
fill(130, floor - 6, 279, floor - 1) -- a step
for x = 170, 209 do fill(x, floor - 6 - (x - 170), x, floor - 7) end -- a slope of 45 degrees
fill(210, floor - 45, 279, floor - 7)
for x = 240, 245 do for y = floor - 45, floor - 30 do sim.partKill(sim.partID(x, y)) end end -- a gap
fill(280, floor + 36, 349, floor + 40) -- a pool
fill(280, floor - 40, 349, floor + 35, "WATR")
fill(350, floor - 45, 600, floor + 40)
fill(450, floor - 100, 452, floor - 46) -- a thin wall
local man = sim.partCreate(-1, 25, floor - 15, E"STKM")
local marks = {
	{ 55, "start" }, { 115, "over the bumps" }, { 145, "up the step" }, { 215, "up the slope" },
	{ 265, "over the gap" }, { 300, "in the pool" }, { 370, "out of the pool" },
}
local frame, furthest = 0, 0
sim.paused(false)
evt.register(evt.aftersim, function()
	frame = frame + 1
	local x = sim.partProperty(man, "x")
	furthest = math.max(furthest, x)
	if marks[1] and x > marks[1][1] then
		print("stickman is " .. table.remove(marks, 1)[2])
	end
	if frame == 1200 then
		print("stickman is " .. (furthest < 450 and x > 440 and "in front of the wall" or "at " .. x .. ", was at " .. furthest))
		io.stdout:flush()
		os.exit(0)
	end
end)
