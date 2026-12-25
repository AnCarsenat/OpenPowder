-- Name: Keys
local function press(what) return function() _G.pressed(what) end end
mods.shortcut("default", "On its default key", "Shift+Ctrl+M", press("default"))
mods.shortcut("clash", "Wants Ctrl+C", "Ctrl+C", press("clash"))
mods.shortcut("chosen", "On a key from the preferences", "J", press("chosen"))
mods.shortcut("none", "Without a key", nil, press("none"))
mods.shortcut("error", "Has an error", "O", function() error("in a shortcut") end)
