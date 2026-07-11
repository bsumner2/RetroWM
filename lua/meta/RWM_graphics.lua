-- Copyright Burt O Sumner ©
---@meta
-- =============================================================================
-- GRAPHICS SUBSYSTEM
-- =============================================================================

---@class RWM.Graphics
RWM.graphics = { }
---@class RWM.Graphics.Icons
RWM.graphics.icon = { }

---@enum RWM.Graphics.Icons.Types
RWM.graphics.icon.type = {
  StandardIconByName=1,
  ImageIconByPath=2
}
---@param id string
---@param type RWM.Graphics.Icons.Types
---@return RWM.Handles.Graphics.Icon
function RWM.graphics.icon.create(id, type) end

---@class RWM.Handles.Graphics
RWM.Handles.Graphics = { }
---@class RWM.Handles.Graphics.Icon Opaque handle for Icon instances
RWM.Handles.Graphics.Icon = { }
