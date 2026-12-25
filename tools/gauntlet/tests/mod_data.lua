-- What mods keep in saves. See mods/data.lua, mod_data.input, and check_mod_data in gauntlet.py.
local function show(...) io.stdout:write("data ", table.concat({ ... }, " "), "\n") io.stdout:flush() end
local function text(v)
	if type(v) == "string" and #v > 100 then return "#" .. #v .. v:sub(-3) end
	if type(v) == "table" and #v > 100 then return "#" .. #v .. ":" .. string.format("%.17g", v[#v]) end
	if type(v) ~= "table" then return (tostring(v):gsub("%z", "\\0")) end
	local parts = {}
	for k, w in pairs(v) do table.insert(parts, tostring(k) .. "=" .. text(w)) end
	table.sort(parts)
	return "{" .. table.concat(parts, ",") .. "}"
end
function gotData(data) show("got", text(data)) end
if not os.getenv("T_OPEN") then
	evt.register(evt.keypress, function(key)
		local c = key > 0 and key < 256 and string.char(key) or ""
		if c == "b" then badData = not badData show("bad", tostring(badData)) return false end
		if c == "l" then loopData = not loopData show("loop", tostring(loopData)) return false end
		if c == "n" then noData = not noData show("none", tostring(noData)) return false end
		if c == "g" then bigData = not bigData show("big", tostring(bigData)) return false end
		if c == "c" then show("clear") sim.clearSim() sim.partCreate(-1, 300, 200, elem.DEFAULT_PT_DMND) return false end
		if c == "v" then show("reload") mods.reload("data") return false end
		if c == "e" then for _, mod in ipairs(mods.list()) do show("error", tostring(mod.error)) end return false end
		if c == "q" then os.exit(0) end
	end)
else
	local n = 0
	evt.register(evt.tick, function()
		n = n + 1
		if n == 20 then
			show("opened", "parts", sim.partCount(), "error", tostring(mods and mods.list()[1] and mods.list()[1].error))
			if not os.getenv("T_SAVE") then os.exit(0) end
		end
	end)
	evt.register(evt.keypress, function(key) if key == string.byte("q") then os.exit(0) end end)
end
