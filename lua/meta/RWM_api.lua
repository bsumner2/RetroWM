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

-- =============================================================================
-- WINDOW MANAGEMENT SUBSYSTEM
-- =============================================================================
---@class RWM.Windows
RWM.window = { }

---Closes the window currently in focus
function RWM.window.close() end

---Moves input focus through your window stack.
---@param direction integer Move focus either:
---Backward (-N) to Nth recently used window.
--- -OR-
---Forward (+N) to Nth to last recently used window.
function RWM.window.cycle(direction) end


-- =============================================================================
-- NOTIFICATION MANAGEMENT SUBSYSTEM
-- =============================================================================
---@class RWM.Notifications
RWM.notification = { }
---@param notif_id string? ID for notification. Useful for when you want to 
---update an existing notif.
---@param title string? Notif title. Can be nil if notif has no title.
---@param body string? Notif body. Can be nil if notif has no body text.
---@param icon RWM.Handles.Graphics.Icon? Notif icon. Can be nil if 
---notif has no icon.
---@return RWM.Handles.Notification Handle for notification instance
function RWM.notification.create(notif_id, title, body, icon) end


---@class RWM.Handles.Notification Opaque handle for Notification instances
RWM.Handles.Notification = { }

function RWM.Handles.Notification:display() end
---Mutates the notification this handle is linked to
---@param title string? New string to update title of notif to. Can be nil if 
---title isn't to be updated.
---@param body string? New string to update body of notif to. Can be nil if body
---isn't to be updated.
---@param icon RWM.Handles.Graphics.Icon? New icon to update icon of notif to.
---Can be nil if icon isn't to be updated.
function RWM.Handles.Notification:update(title, body, icon) end

-- =============================================================================
-- GRAPHICS SUBSYSTEM
-- =============================================================================

---@class RWM.Graphics
RWM.graphics = { }
---@class RWM.Graphics.Icons
RWM.graphics.icon = { }

---@class RWM.Graphics.Icons.Types
---@field StandardIconByName integer
---@field ImageIconByPath integer
RWM.graphics.icon.type = { }
---@param id string
---@param type RWM.Graphics.Icons.Types
---@return RWM.Handles.Graphics.Icon
function RWM.graphics.icon.create(id, type) end

---@class RWM.Handles.Graphics
RWM.Handles.Graphics = { }
---@class RWM.Handles.Graphics.Icon Opaque handle for Icon instances
RWM.Handles.Graphics.Icon = { }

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

---@class RWM.Keys.Keysyms
---Standard keyboard keysym values synchronized from <X11/keysymdef.h>.
---@field XK_Return integer The Return / Enter key
---@field XK_Escape integer The Escape key
---@field XK_Tab integer The Tab key
---@field XK_Space integer The Spacebar key
---@field XK_BackSpace integer The Backspace key
---@field XK_Comma integer The Comma key
---@field XK_Semicolon integer The Semicolon key
---@field XK_Period integer The period key
---@field XK_Equal integer The Equals key
---@field XK_Hyphen integer The Hyphen key
------ Alphanumeric Core ---
---@field XK_a integer The 'a' key
---@field XK_b integer The 'b' key
---@field XK_c integer The 'c' key
---@field XK_d integer The 'd' key
---@field XK_e integer The 'e' key
---@field XK_f integer The 'f' key
---@field XK_g integer The 'g' key
---@field XK_h integer The 'h' key
---@field XK_i integer The 'i' key
---@field XK_j integer The 'j' key
---@field XK_k integer The 'k' key
---@field XK_l integer The 'l' key
---@field XK_m integer The 'm' key
---@field XK_n integer The 'n' key
---@field XK_o integer The 'o' key
---@field XK_p integer The 'p' key
---@field XK_q integer The 'q' key
---@field XK_r integer The 'r' key
---@field XK_s integer The 's' key
---@field XK_t integer The 't' key
---@field XK_u integer The 'u' key
---@field XK_v integer The 'v' key
---@field XK_w integer The 'w' key
---@field XK_x integer The 'x' key
---@field XK_y integer The 'y' key
---@field XK_z integer The 'z' key
------ Row Numbers ---
---@field XK_0 integer The '0' key
---@field XK_1 integer The '1' key
---@field XK_2 integer The '2' key
---@field XK_3 integer The '3' key
---@field XK_4 integer The '4' key
---@field XK_5 integer The '5' key
---@field XK_6 integer The '6' key
---@field XK_7 integer The '7' key
---@field XK_8 integer The '8' key
---@field XK_9 integer The '9' key
RWM.key.keysym = {}



