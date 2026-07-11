-- Copyright Burt O Sumner ©
return {
  default_tiling_layout_cb = function(scr_width, scr_height)
    local xy = {x=0,y=0}
    local dim = {width = scr_width,height = scr_height}
    local vert = false
    for window, total, remainder in RWM.window.each() do
      if 0 == remainder then
        window.position = xy
        window.size = dim
        break
      end
      if vert then
        dim.height = dim.height/2
      else
        dim.width = dim.width/2
      end
      window.position = xy
      window.size = dim
      if vert then
        xy.y = xy.y+dim.height
        vert = false
      else
        xy.x = xy.x+dim.width
        vert = true
      end
    end
  end
}
