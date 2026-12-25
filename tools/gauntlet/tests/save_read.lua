for _, name in ipairs{ os.getenv("T_S"), os.getenv("T_G"), os.getenv("T_H") } do
	sim.clearSim()
	if name == os.getenv("T_H") and sim.worldSize then sim.worldSize(2000, 1200) end
	local result, message = sim.loadStamp(name, 0, 0)
	local count = 0
	for _ in sim.parts() do count = count + 1 end
	local far = ""
	if name == os.getenv("T_H") and sim.worldSize then
		far = string.format(" far=%s,%d,%.1f", tostring(sim.partID(1990, 1190) ~= nil), sim.wallMap(495, 295), sim.pressure(490, 290))
	end
	io.stdout:write(string.format("OPEN %s r=%s %s parts=%d wall=%d%s\n", name, tostring(result), tostring(message), count, sim.wallMap(51, 51), far))
end
io.stdout:flush()
os.exit(0)
