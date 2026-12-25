-- Name: Alpha mod
-- Version: 1.0
-- Description: Adds an element, a tool and a button
local name, folder = ...
local util = require("util")
assert(require("util") == util)
print("mod alpha starts", name, folder, util.version, loads)
loads = (loads or 0) + 1 -- a global variable of this mod, gone after reloading

local element = elem.allocate("ALPHA", "ONE")
elem.element(element, elem.element(elem.DEFAULT_PT_DMND))
elem.property(element, "Name", "ALPH")
elem.property(elem.DEFAULT_PT_DUST, "Weight", 12)
local tool = tools.allocate("ALPHA", "TOOL")
tools.property(tool, "Name", "ALTL")
ui.addComponent(ui.button(100, 100, 50, 16, "alpha"))
util.listen(function()
	_G.alphaTicks = (_G.alphaTicks or 0) + 1
end)
mods.onUnload(function()
	print("mod alpha unloads")
	_G.alphaTicks = nil
end)
