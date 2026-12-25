evt.register(evt.tick, function() _G.brokenTicks = (_G.brokenTicks or 0) + 1 end)
error("on purpose")
