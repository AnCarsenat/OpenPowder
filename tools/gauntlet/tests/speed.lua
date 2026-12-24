sim.ensureDeterminism(true); sim.randomSeed(1,2,3,4); tpt.setfpscap(2)
for x=10,600 do for y=150,370 do sim.partCreate(-1,x,y,(x%40<20) and elem.DEFAULT_PT_WATR or elem.DEFAULT_PT_DUST) end end
local f=0; local t; evt.register(evt.aftersim,function() f=f+1 if f==20 then t=os.clock() end if f==320 then io.stdout:write(string.format("perf cpu ms/frame %.2f\n",(os.clock()-t)*1000/300)); for l in io.lines("/proc/self/status") do local kb=l:match("^VmHWM:%s*(%d+)") if kb then io.stdout:write("memory ",kb,"\n") end end io.stdout:flush(); os.exit(0) end end)
