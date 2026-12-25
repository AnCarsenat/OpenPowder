-- Mods are loaded, reloaded and switched off one by one, and leave nothing behind. The mods are in the folder mods.
local step, wait = 0, 0
local function show(...)
	local parts = {}
	for i = 1, select("#", ...) do parts[i] = tostring((select(i, ...))) end
	io.stdout:write("mod ", table.concat(parts, " "), "\n")
	io.stdout:flush()
end
print = function(...) local t = { ... } t[1] = t[1]:gsub("^mod ", "") show(unpack(t, 1, select("#", ...))) end

local id
local function state(label)
	local found = elem.getByName("ALPH")
	show(label, "element", found == id, "tool", tools.index.ALPHA_TOOL_TOOL ~= nil, "weight", elem.property(elem.DEFAULT_PT_DUST, "Weight"),
		"particles", sim.partCount(), "ticks", (alphaTicks or 0) > 0, "global", loads)
	alphaTicks = nil
	for _, mod in ipairs(mods.list()) do
		show("  ", mod.name, mod.title, mod.version, mod.enabled and "on" or "off", mod.loaded and "loaded" or "not", mod.error)
	end
end
local function edit(path, from, to)
	local f = assert(io.open(path)) local text = f:read("*a") f:close()
	text = text:gsub(from, to)
	f = assert(io.open(path, "w")) f:write(text) f:close()
end

local steps = {
	function()
		id = elem.getByName("ALPH")
		sim.partCreate(-1, 300, 200, id)
		sim.partCreate(-1, 310, 200, elem.DEFAULT_PT_DMND)
		state("start")
		show("broken handler stays", brokenTicks ~= nil)
		edit("mods/alpha/util.lua", "version = 1", "version = 2")
		show("reload", mods.reload("alpha"))
	end,
	function()
		state("reloaded")
		show("stop", mods.stop("alpha"))
	end,
	function()
		state("stopped")
		show("start", mods.start("alpha"))
	end,
	function()
		state("again")
		edit("mods/alpha/util.lua", "local util", "os.remove('x') local util")
		local ok, risks = mods.reload("alpha")
		show("reload with something new", ok, risks[1], #risks)
		ok, risks = mods.start("risky")
		show("risky", ok, risks[1], #risks)
		show("missing", pcall(mods.start, "missing"))
		show("onUnload", pcall(mods.onUnload, print))
	end,
	function()
		state("end")
		local function check(code) show("check", code:gsub("\n", " "), "gives", #mods.check(code), table.concat(mods.check(code), ", ") .. ".") end
		check("print(os.time(), math.floor(1), x.os.execute)")
		check("os.execute('x') os.execute('y')")
		check("-- os.execute()\nlocal s = 'io.popen' --[[ io.open() ]] local t = [==[ dofile() ]==]")
		check("local o = os o.execute()")
		check("_G['os'].execute() _G.os.execute() _G.mine = 1")
		check("local ffi = require('ffi') local x = require 'ffi' local y = require(z) require 'util'")
		check("loadstring(http.get('x'):finish())()")
		check("local os = 1 return ''..os.execute")
		check("fs.list('.') fs.removeFile('x') io.open('x') sim.partCreate(1,2,3,4) sim.deleteStamp('x')")
		check("\27LJ binary")
		check("'unfinished \\")
		check("[==[ unfinished")
	end,
	function() os.exit(0) end,
}
evt.register(evt.tick, function()
	wait = wait + 1
	if wait % 8 == 0 then
		step = step + 1
		steps[step]()
	end
end)
