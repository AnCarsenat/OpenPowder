-- Places used by Script Manager, TPTMulti and RCA's HUD. The first two draw their buttons themselves and cover
-- the third.
local function button(name, x, y, visible)
	local b = Button:new(x, y, 15, 15, name)
	b:visible(visible)
	b:action(function() io.stdout:write("click ", name, "\n") io.stdout:flush() end)
	ui.addComponent(b)
	return b
end
local buttons = {
	covered = button("covered", 613, 97, true),
	hidden = button("hidden", 597, 97, false), -- shown later by its script, so its place is not free
	decorated = button("decorated", 613, 65, true), -- has something drawn on top on purpose
	elsewhere = button("elsewhere", 300, 97, true),
}
sim.paused(true)
local ticks, parts = 0, 0
evt.register(evt.tick, function()
	gfx.drawRect(613, 103, 15, 15)
	gfx.drawRect(613, 119, 15, 16)
	gfx.drawRect(613, 65, 15, 15)
	gfx.drawRect(296, 94, 15, 15)
	ticks = ticks + 1
	if sim.partCount() ~= parts then
		parts = sim.partCount()
		print("parts", parts)
	end
	if ticks == 1 or ticks == 5 then
		for _, name in ipairs({ "covered", "hidden", "decorated", "elsewhere" }) do
			print("pos", ticks, name, buttons[name]:position())
		end
	end
end)
