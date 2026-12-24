sim.paused(true); tpt.setdebug(0); local n=0; for t=1,180 do local ok,nm=pcall(elem.property,t,"Name"); if ok and nm then n=n+1; local x,y=10+(n%28)*21,20+math.floor(n/28)*40; for a=0,14 do for b=0,14 do sim.partCreate(-1,x+a,y+b,t) end end end end
for i=1,15 do sim.wallMap(i*8,85,4,3,i) end; for x=0,40 do sim.pressure(80+x,70,x-20) end; tpt.hud(0)
