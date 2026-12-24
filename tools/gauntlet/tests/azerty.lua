local last
evt.register(evt.tick,function()
 local s=string.format("zoom=%s paused=%s parts=%d preset=%s hud=%s dbg=%s", tostring(ren.zoomEnabled()), tostring(sim.paused()), sim.NUM_PARTS or 0, table.concat(ren.renderModes(),",").."|"..table.concat(ren.displayModes(),",").."|"..ren.colorMode(), tostring(ren.hud()), tostring(ren.debugHud()))
 if s~=last then print(s); io.stdout:flush(); last=s end
end)
evt.register(evt.keypress,function(k,sc) print("press key="..k.." scan="..sc); io.stdout:flush() end)
