local util = { version = 1 }
function util.listen(f)
	return evt.register(evt.tick, f)
end
return util
