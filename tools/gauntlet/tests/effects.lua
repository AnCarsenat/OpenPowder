-- Blobs, blur, glow and fire behind a gravity lens, which stays when the game is paused. Not at the right edge,
-- because in the official game they shine on the first pixels of the menu.
sim.newtonianGravity(true) tpt.setdebug(0) tpt.hud(0)
for _, p in ipairs{ { 150, 150 }, { 420, 250 } } do for d = 0, 12 do for e = 0, 3 do sim.partCreate(-1, p[1] + d, p[2] + e, elem.DEFAULT_PT_NBHL) end end end
local frames, done = 0, false
evt.register(evt.aftersim, function() frames = frames + 1 end)
evt.register(evt.tick, function()
	if frames < 60 or done then return end
	done = true
	sim.paused(true)
	for i in sim.parts() do sim.partKill(i) end
	for x = 0, 151 do for y = 0, 95 do sim.pressure(x, y, 0) end end
	local names = { "WATR", "FIRE", "PLUT", "OIL", "PLSM", "METL", "LAVA", "DUST", "URAN", "GLOW", "LCRY", "ACID", "DEUT" }
	for x = 0, 599 do for y = 0, 383 do
		local tile = math.floor(x / 24) + math.floor(y / 24) * 5
		local dense = math.floor(y / 24) % 2 == 0
		if x % 24 < 14 and y % 24 < 14 and (dense or (x % 5 == 0 and y % 5 == 0)) then
			sim.partCreate(-1, x, y, elem["DEFAULT_PT_" .. names[tile % #names + 1]])
		end
	end end
	local strongest = 0
	for x = 0, 151 do for y = 0, 95 do local a, b = sim.gravityField(x, y) strongest = math.max(strongest, math.abs(a), math.abs(b)) end end
	io.stdout:write(string.format("lens %.3f particles %d\n", strongest, sim.partCount())) io.stdout:flush()
end)
