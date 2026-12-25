-- Writes a save with physicsFixes on, or with T_OPEN shows what is in the save that the game was started with.
local frame = 0
evt.register(evt.tick, function()
	frame = frame + 1
	if frame ~= 10 then return end
	if os.getenv("T_OPEN") then
		local n = 0
		for _ in sim.parts() do n = n + 1 end
		print(string.format("fixes=%s parts=%d", tostring(sim.physicsFixes and sim.physicsFixes()), n))
	else
		sim.partCreate(-1, 100, 100, elem.DEFAULT_PT_DMND)
		sim.physicsFixes(true)
		sim.saveStamp(0, 0, 611, 383)
	end
	io.stdout:flush()
	os.exit(0)
end)
