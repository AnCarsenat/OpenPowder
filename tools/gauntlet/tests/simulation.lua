-- Random mess of every element; prints a hash of the whole state regularly.
local MODE,GRAV=tonumber(os.getenv("T_EDGE")),os.getenv("T_GRAV")=="1"
sim.edgeMode(MODE); sim.newtonianGravity(GRAV); sim.ambientHeatSim(true); sim.waterEqualization(1)
sim.ensureDeterminism(true); sim.randomSeed(1,2,3,4)
local seed=12345; local function rnd(n) seed=(seed*1103515245+12345)%2147483648; return math.floor(seed/65536)%n end
local ids={}; for i=1,255 do local ok,n=pcall(elem.property,i,"Name"); if ok and n and i~=elem.DEFAULT_PT_STKM and i~=elem.DEFAULT_PT_STKM2 and i~=elem.DEFAULT_PT_FIGH and i~=elem.DEFAULT_PT_BHOL and i~=elem.DEFAULT_PT_VOID and i~=elem.DEFAULT_PT_SING then ids[#ids+1]=i end end
for b=1,220 do local e=ids[rnd(#ids)+1]; local x,y=rnd(600)+4,rnd(370)+4; for dx=0,11 do for dy=0,11 do if x+dx<608 and y+dy<380 then sim.partCreate(-1,x+dx,y+dy,e) end end end end
for i=1,40 do sim.wallMap(rnd(150),rnd(94),3,1,rnd(15)+1) end
sim.partCreate(-1,300,40,elem.DEFAULT_PT_STKM); sim.partCreate(-1,320,40,elem.DEFAULT_PT_STKM2)
local f=0
local function H() local h=0; local function a(v) h=(h*31+math.floor(v*1000))%4294967291 end
 local n=0; for i in sim.parts() do n=n+1; a(i); for _,p in ipairs{"type","x","y","vx","vy","temp","life","ctype","tmp","tmp2"} do a(sim.partProperty(i,p)) end end
 for x=0,152,3 do for y=0,95,3 do a(sim.pressure(x,y)); a(sim.velocityX(x,y)); a(sim.ambientHeat(x,y)) end end return n,h end
evt.register(evt.aftersim,function() f=f+1; if f==1 or f%10==0 or f<0 then io.stdout:write(string.format("f=%d n=%d h=%d\n",f,H())); io.stdout:flush() end if f==250 then os.exit(0) end end)
