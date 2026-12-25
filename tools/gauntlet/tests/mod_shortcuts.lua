-- Shortcuts that mods define, see mods/keys.lua and mod_shortcuts.input
local function show(...) io.stdout:write((("key " .. table.concat({ ... }, " ")):gsub(" +$", "")), "\n") io.stdout:flush() end
function pressed(what) show("shortcut", what) end
local block = false
evt.register(evt.keypress, function(key, scan, rep, shift, ctrl, alt)
	if key == string.byte("q") then os.exit(0) end
	if key == string.byte("t") then block = not block show("block", tostring(block)) return false end
	if key == string.byte("v") then mods.reload("keys") return false end
	if key == string.byte("x") then mods.stop("keys") return false end
	if key == string.byte("e") then
		for _, mod in ipairs(mods.list()) do if mod.name == "keys" then show("error", tostring(mod.error)) end end
		show("again", tostring(pcall(mods.shortcut, "mine", "Mine", "I", pressed)))
		show("again", select(2, pcall(mods.shortcut, "mine", "Mine", "I", pressed)))
		show("again", select(2, pcall(mods.shortcut, "bad", "Bad", "Ctrl+Nonsense", pressed)))
		return false
	end
	show("raw", string.char(key), shift and "shift" or "", ctrl and "ctrl" or "")
	if block then return false end
end)
