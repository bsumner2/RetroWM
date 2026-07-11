-- Copyright Burt O Sumner ©
---@meta
-- =============================================================================
-- WINDOW MANAGEMENT SUBSYSTEM
-- =============================================================================
---@class RWM.Windows
RWM.window = { }

---Closes the window currently in focus.
function RWM.window.close_current() end

---Get handle for window currently in focus.
---@return RWM.Handles.Window
function RWM.window.get_current() end

---Moves input focus through your window stack.
---@param direction integer Move focus either:
---Backward (-N) to Nth recently used window.
--- -OR-
---Forward (+N) to Nth to last recently used window.
function RWM.window.cycle(direction) end

---Registers a layout function that RetroWM will trigger whenever window distributions,
---client counts, or screen dimensions change.
---@param layout_cb fun(screen_width: integer, screen_height: integer) The layout callback function. 
---TODO: decide whether to add the window iterator as a param list so that the user can do a for win in <iter param> do ... end
---Or leave the responsibility up to the user to get the iterator thru for win in RWM.window.each() do ... end
function RWM.window.set_layout(layout_cb) end

---Creates and returns a new window iterator function starting at the head of the managed client stack.
---@return fun() : (window : RWM.Handles.Window?, total : integer?, remaining : integer?)
function RWM.window.each() end

-- =============================================================================
-- OPAQUE HANDLES FOR CLIENTS & ITERATION
-- =============================================================================
---@alias RWM.Handles.Window.Position { x:integer, y:integer }
---@alias RWM.Handles.Window.Size { width:integer, height:integer }
---@alias RWM.Handles.Window.Class { [1]:string, [2]:string } [1] = Class Name, [2] = Instance name

---@class RWM.Handles.Window Semi-Opaque wrapper around a managed client window frame.
---@field position RWM.Handles.Window.Position?  Nil iff win_handle not linked to active client
---@field size RWM.Handles.Window.Size? Nil iff win_handle not linked to active client
---@field class RWM.Handles.Window.Class? Nil iff win_handle not linked to active client
---@field title string? Nil iff win_handle not linked to active client
---@field move_resize fun(self : RWM.Handles.Window, x : integer, y : integer, width : integer, height : integer) Move and resize window. Call with : operator
---@field focus fun(self : RWM.Handles.Window) Set focus on given window. Call with : operator
---@field close fun(self : RWM.Handles.Window) Close given window. Call with : operator

RWM.Handles.Window = { }
