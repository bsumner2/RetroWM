-- Copyright Burt O Sumner ©
---@meta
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
