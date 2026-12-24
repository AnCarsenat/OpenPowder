sim.newtonianGravity(true)
for _,p in ipairs{{100,100},{400,200},{550,330},{30,350}} do for d=0,20 do sim.partCreate(-1,p[1]+d,p[2],elem.DEFAULT_PT_NBHL) end end
if os.getenv("T_BIG") then sim.worldSize(true); for d=0,20 do sim.partCreate(-1,900+d,560,elem.DEFAULT_PT_NBHL) end end
local f=0; evt.register(evt.aftersim,function() f=f+1 if f==60 then local w=os.getenv("T_BIG") and 254 or 152; local hh=os.getenv("T_BIG") and 159 or 95
 local h,m=0,0; for x=0,w do for y=0,hh do local a,b=sim.gravityField(x,y); h=(h*31+math.floor(a*1e6)+math.floor(b*1e6)*7)%4294967291; m=math.max(m,math.abs(a)+math.abs(b)) end end
 for x=0,w do for y=0,hh do io.stdout:write(string.format("F %.9g %.9g\n",sim.gravityField(x,y))) end end
 local a,b=sim.gravityField(w-40,hh-10); io.stdout:write(string.format("G hash=%d max=%.4f sample=%.5f,%.5f\n",h,m,a,b)); io.stdout:flush(); os.exit(0) end end)
