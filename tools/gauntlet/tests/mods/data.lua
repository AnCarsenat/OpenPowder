-- Name: Data
local state = { visits = 0 }
mods.saveData(function()
	if _G.badData then return { print } end
	if _G.loopData then local t = {} t.t = t return t end
	if _G.noData then return nil end
	return state
end, function(data)
	_G.gotData(data)
	state = data or { visits = 0 }
	state.visits = state.visits + 1
	state.list = { 1.5, -2, "a\0b", { yes = true, no = false } }
	state[12] = 1 / 0
end)
