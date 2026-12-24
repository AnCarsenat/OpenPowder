local function P(...) io.stdout:write(string.format(...),"\n"); io.stdout:flush() end
local function chk(n,c) P("%s %s",c and "PASS" or "FAIL",n) end
pcall(function() tpt.hook_timeout=60000 end); local D,S=elem.DEFAULT_PT_DUST,elem.DEFAULT_PT_DMND
sim.paused(true)
sim.partCreate(-1,100,100,S); chk("std size",({sim.worldSize()})[1]==612)
chk("std oob refused",sim.partCreate(-1,800,500,S)==-1)
sim.worldSize(true); local w,h=sim.worldSize(); chk("large size "..w.."x"..h,w==1020 and h==640)
chk("content kept on grow",sim.partID(100,100)~=nil)
chk("create far",sim.partCreate(-1,1000,620,S)>=0); chk("far oob refused",sim.partCreate(-1,1020,300,S)==-1)
sim.wallMap(240,150,3,3,8); sim.pressure(230,140,50); chk("far pressure",sim.pressure(230,140)==50)
local st=sim.saveStamp(0,0,1019,639); chk("stamp saved "..tostring(st),st~=nil)
sim.createBox(900,500,950,550,D); local n=0; for _ in sim.parts() do n=n+1 end; chk("box far "..n,n==51*51+2)
sim.floodParts(800,300,elem.DEFAULT_PT_WATR); n=0; for _ in sim.parts() do n=n+1 end; chk("flood fills world "..n, n==1012*632-144)
sim.takeSnapshot(); sim.worldSize(false); n=0; for _ in sim.parts() do n=n+1 end
chk("shrink crops "..n,({sim.worldSize()})[1]==612 and n>=604*376); chk("shrink keeps",sim.partID(100,100)~=nil)
sim.historyRestore(); chk("undo restores large",({sim.worldSize()})[1]==1020); n=0; for _ in sim.parts() do n=n+1 end; chk("undo content "..n,n==1012*632-144)
sim.clearSim(); 
sim.worldSize(true); sim.loadStamp(st,0,0); chk("stamp reload",sim.partID(1000,620)~=nil and sim.partID(100,100)~=nil and sim.wallMap(241,151)==8)
sim.clearSim(); sim.worldSize(true)
local seed=99; local function rnd(m) seed=(seed*1103515245+12345)%2147483648; return math.floor(seed/65536)%m end
for i=1,255 do local ok,nm=pcall(elem.property,i,"Name"); if ok and nm then for k=1,3 do local x,y=rnd(980)+5,rnd(600)+5; for dx=0,14 do for dy=0,14 do sim.partCreate(-1,x+dx,y+dy,i) end end end end end
sim.edgeMode(tonumber(os.getenv("T_EDGE"))); sim.newtonianGravity(true); sim.ambientHeatSim(true); sim.waterEqualization(1); tpt.setdebug(0)
for i=1,60 do sim.wallMap(rnd(250),rnd(158),3,1,rnd(15)+1) end
ren.camera(0.6); sim.paused(false)
local f=0; local t0=os.clock(); evt.register(evt.aftersim,function() f=f+1; if f==tonumber(os.getenv("T_N")) then local far=0; for i in sim.parts() do local x,y=sim.partPosition(i); if x>650 then far=far+1 end; if x<0 or y<0 or x>=1020 or y>=640 then P("FAIL oob part") end end P("PASS ran %d frames, %d parts beyond x=650, cpu/frame %.1f ms",f,far,(os.clock()-t0)*1000/f); os.exit(0) end end)
