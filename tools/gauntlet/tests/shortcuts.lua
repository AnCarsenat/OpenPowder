local g=function() return string.format("grav=%s air=%s edge=%s newt=%s aheat=%s brush=%s,%s deco=%s", sim.gravityMode(), sim.airMode(), sim.edgeMode(), tostring(sim.newtonianGravity()), tostring(sim.ambientHeatSim()), tpt.brushx, tpt.brushy, tostring(ren.decorations())) end; local L; evt.register(evt.tick,function() local s=g(); if s~=L then print(s) L=s end end)
local last
evt.register(evt.tick,function()
 local s=string.format("zoom=%s paused=%s parts=%d preset=%s hud=%s dbg=%s", tostring(ren.zoomEnabled()), tostring(sim.paused()), sim.NUM_PARTS or 0, table.concat(ren.renderModes(),",").."|"..table.concat(ren.displayModes(),",").."|"..ren.colorMode(), tostring(ren.hud()), tostring(ren.debugHud()))
 if s~=last then print(s); io.stdout:flush(); last=s end
end)
evt.register(evt.keypress,function(k,sc) print("press key="..k.." scan="..sc); io.stdout:flush() end)
