
-- Copyright Burt O Sumner ©
---@meta
-- =============================================================================
-- THE KEYBOARD REGISTRATION SUBSYSTEM
-- =============================================================================

---@class RWM.Keys
---The subsystem handling keyboard registration and layout binds.
RWM.key = {}

---Binds a global hotkey shortcut combination within the X11 server environment.
---@param modifiers integer The bitwise OR'd mask of modifier keys (e.g., RWM.key.modifier.Mod4 + RWM.key.modifier.Shift).
---@param keysym integer The raw X11 Keysym integer identifier representing the physical key (e.g., RWM.key.keysym.XK_Return).
---@param callback fun() The Lua closure function executed when the key combination is triggered.
function RWM.key.bind(modifiers, keysym, callback) end

-- =============================================================================
-- INTERNALLY REFLECTED CONSTANTS (POPULATED BY LIBX11 IN C)
-- =============================================================================

---@class RWM.Keys.Modifiers
---Bitmask constants representing keyboard modifiers mapped from X.h.
---@field Shift integer The Shift key bitmask
---@field Control integer The Control key bitmask
---@field Alt integer The Alt/Meta key bitmask
---@field ScrLck integer The Scroll Lock key bitmask
---@field Super integer The Super/Logo/Windows key bitmask
RWM.key.modifier = {}

