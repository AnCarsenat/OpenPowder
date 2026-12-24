for _,n in ipairs{os.getenv("T_S"),os.getenv("T_G")} do sim.clearSim(); local r,m=sim.loadStamp(n,0,0); local c=0; for _ in sim.parts() do c=c+1 end
io.stdout:write(string.format("OPEN %s r=%s %s parts=%d wall=%d\n",n,tostring(r),tostring(m),c,sim.wallMap(51,51))) end io.stdout:flush() os.exit(0)
