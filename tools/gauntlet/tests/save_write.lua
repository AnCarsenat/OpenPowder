local e=elem; for i=1,60 do sim.partCreate(-1,100+i,100,e.DEFAULT_PT_DMND); sim.partCreate(-1,100+i,200,e.DEFAULT_PT_PIPE) end; sim.wallMap(50,50,4,4,8); sim.pressure(20,20,30)
io.stdout:write("STAMP ",tostring(sim.saveStamp(0,0,611,383)),"\n")
if sim.worldSize then sim.worldSize(true); sim.partCreate(-1,900,500,e.DEFAULT_PT_DMND); io.stdout:write("BIG ",tostring(sim.saveStamp(0,0,1019,639)),"\n") end io.stdout:flush(); os.exit(0)
