-- Copyright Burt O Sumner ©
---@meta
-- This file exists solely for the Lua Language Server (LuaLS) to understand
-- the intrinsic C-defined APIs injected by RetroWM. It is never executed at runtime.

---@class RWM
---The core global namespace for RetroWM injected directly from the host C engine.
RWM = {}

---@class RWM.Handles An inaccessible table for opaque types.
RWM.Handles = { }
-- =============================================================================
-- GENERAL ACTION FUNCTIONS
-- =============================================================================
---@class RWM.Functions
RWM.fn = { }

---Spawns a background process safely from the window manager environment.
---@param argv string[] An array of strings representing the command and its arguments (e.g., {"st", "-e", "tmux"}).
function RWM.fn.spawn(argv) end

---Gracefully terminates the X11 connection and exits RetroWM.
function RWM.fn.quit() end

---Gracefully restarts the X11 connection and restarts RetroWM.
function RWM.fn.restart() end



