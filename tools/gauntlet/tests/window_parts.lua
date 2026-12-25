-- Drop-down, list and panel in a window of a script. See window_parts.input
local function show(...) io.stdout:write("part ", table.concat({ ... }, " "), "\n") io.stdout:flush() end
local function get(f, ...) local i, text = f(...) return tostring(i) .. " " .. tostring(text) end

local window = ui.window(100, 50, 300, 200)
local dropdown = ui.dropdown(10, 10, 100, 16, { "one", "same", "same", "four" })
show("dropdown", get(dropdown.selected, dropdown), #dropdown:options())
dropdown:action(function(sender, index, text) show("dropdown", tostring(sender == dropdown), index, text) end)

local names = {}
for i = 1, 40 do names[i] = "item " .. i end
local list = ui.list(10, 40, 100, 140, names)
show("list", get(list.selected, list), #list:items())
list:action(function(sender, index, text) show("list", tostring(sender == list), index, text) end)

local panel = ui.panel(130, 40, 150, 140) -- filled before it is in the window
local boxes = {}
for i = 1, 20 do
	boxes[i] = ui.checkbox(5, (i - 1) * 20, 100, 16, "box " .. i)
	boxes[i]:action(function(sender, checked) show("box", i, tostring(sender == boxes[i]), tostring(checked)) end)
	panel:addComponent(boxes[i])
end
show("panel", panel:innerHeight())
show("twice", select(2, pcall(panel.addComponent, panel, boxes[1])))
show("nested", select(2, pcall(panel.addComponent, panel, ui.panel(0, 0, 10, 10))))
show("wrong", tostring(pcall(panel.addComponent, panel, 1)), tostring(pcall(dropdown.options, dropdown, { {} })), tostring(pcall(dropdown.selected, dropdown, 5)), tostring(pcall(list.selected, list, 41)))
window:addComponent(dropdown)
window:addComponent(list)
window:addComponent(panel)
window:onKeyPress(function(key)
	local c = key > 0 and key < 256 and string.char(key) or ""
	if c == "s" then list:selected(35) dropdown:selected(3) show("set", get(list.selected, list), get(dropdown.selected, dropdown)) end
	if c == "r" then
		-- without the components that are in it: these must neither be drawn nor crash
		for i = 1, 15 do panel:removeComponent(boxes[i]) boxes[i] = nil end
		list:items({ "new" })
		collectgarbage() collectgarbage()
		show("removed", panel:innerHeight(), get(list.selected, list))
	end
	if c == "d" then panel = nil window:removeComponent(list) list = nil collectgarbage() show("dropped") end
	if c == "c" then ui.beginColourPicker(0xFF336699, function(colour) show("colour", string.format("%08X", colour)) end) end
	if c == "q" then os.exit(0) end
end)
local shown = false
evt.register(evt.tick, function()
	if not shown then shown = true ui.showWindow(window) end
end)
