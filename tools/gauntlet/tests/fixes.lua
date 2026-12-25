-- Drawing LDTC on a cloner sets what it clones, like drawing DTEC does.
local function P(...) print(...) io.stdout:flush() end
local id = sim.partCreate(-1, 100, 100, elem.DEFAULT_PT_CLNE)
for _, name in ipairs({ "LDTC", "DTEC", "CONV" }) do
	sim.partProperty(id, "ctype", 0)
	sim.partCreate(-2, 100, 100, elem["DEFAULT_PT_" .. name])
	P("ctype " .. name .. " " .. elem.property(sim.partProperty(id, "ctype"), "Name"))
end
-- Scripts are told that the game closes even if another window, here the console, is on top.
evt.register(evt.close, function() P("close event") end)
-- Signs can show tmp3 and tmp4.
sim.partProperty(id, "tmp3", 33)
sim.partProperty(id, "tmp4", 44)
P("sign " .. sim.signs[sim.signs.new("{tmp3} {tmp4}", 100, 100)].displayText)
