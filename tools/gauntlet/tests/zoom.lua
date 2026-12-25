sim.paused(true); tpt.brushx=0; tpt.brushy=0; sim.partCreate(-1,100,100,elem.DEFAULT_PT_DMND)
local last; evt.register(evt.tick,function()
 if not last and tpt.mousex~=100 then return end -- until the script moves the mouse it is anywhere
 local x0,y0,x1,y1=9999,9999,-1,-1; local n=0
 for i in sim.parts() do if sim.partProperty(i,"type")==elem.DEFAULT_PT_DUST then local x,y=sim.partPosition(i); n=n+1; x0=math.min(x0,x) y0=math.min(y0,y) x1=math.max(x1,x) y1=math.max(y1,y) end end
 local s,ox,oy=ren.camera(); local ax,ay=sim.adjustCoords(tpt.mousex,tpt.mousey)
 local l=string.format("cam=%g,%g,%g mouse=%d,%d world=%d,%d dust=%d [%d,%d..%d,%d] brush=%d left=%s",s,ox,oy,tpt.mousex,tpt.mousey,ax,ay,n,x0,y0,x1,y1,tpt.brushx,tpt.selectedl)
 if l~=last then io.stdout:write(l,"\n") io.stdout:flush() last=l end end)
