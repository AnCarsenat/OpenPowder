local n = 0
evt.register(evt.tick, function()
	n = n + 1
	if n == 3 then error("later") end
end)
