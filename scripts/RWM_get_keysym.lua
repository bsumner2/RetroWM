#!/usr/bin/env lua
-- =============================================================================
-- Copyright Burt O Sumner ©
-- RetroWM Pure Lua Keysym Metadata Generator
-- Scans system X11 header files, parses out keysym macros (ignoring ifdefs),
-- and regenerates lua/meta/RWM_xkeysyms.lua dynamically.
-- =============================================================================

local headers = {
  "/usr/include/X11/keysymdef.h",
  "/usr/include/X11/XF86keysym.h"
}

local outfile = "./lua/meta/RWM_keysymdefs.lua"

local function file_exists(path)
  local f = io.open(path, "r")
  if f then
    f:close()
    return true
  end
  return false
end

local function parse_headers()
  local keysyms = {}

  for _, path in ipairs(headers) do
    if not file_exists(path) then
      io.stderr:write("Warning: Header not found: " .. path .. "\n")
    else
      local file = io.open(path, "r")
      local name_table = { }
      if file then
        for line in file:lines() do
          local name, value, comment = string.match(line, "^%s*#%s*define%s+([XF86]*XK_[%w+_?]+)%s+(0x%x+)%s*(.*)")
          if name and value then
            -- Strip C comments from description
            local clean_comment = ""
            if comment then
              clean_comment = comment:match("/%*%s*(.-)%s*%*/") or comment
              clean_comment = clean_comment:gsub("^%s*", ""):gsub("%s*$", "")
            end
            if clean_comment == "" then
              clean_comment = "Resolved from system headers"
            end
            if false == name_table[name] or nil == name_table[name] then
              name_table[name] = true
              local valtonum = tonumber(value)
              if valtonum==nil then error('Failed to convert number.\n') end
              keysyms[valtonum] = { name = name, comment = clean_comment or '' }
            end
          end
        end
        file:close()
      end
    end
  end
  return keysyms
end

local function generate_keysym_file(keysyms)
  local fp = io.open(outfile, "w")
  if not fp then error('\x1b[1;31m[File IO Error]\x1b[0m: Failed to generate keysym defs file, \x1b[3;1;35m' .. outfile .. '\x1b[0m.') end
  fp:write(
    '-- Copyright Burt O Sumner ©\n',
    '---@meta\n',
    '-- This file exists solely for the Lua Language Server (LuaLS) to understand\n',
    '-- the intrinsic C-defined APIs injected by RetroWM. It is never executed at runtime.\n',
    '-- Keysym table\n',
    '---@class RWM.Keys.Keysyms\n')
  for i,t in pairs(keysyms) do
    fp:write('---@field ', t.name, ' integer  -- ( = ' .. i .. ')')
    if 'string' == type(t.comment) then
      fp:write(' ', t.comment, '\n')
    else
      fp:write('\n')
    end
  end
  fp:write('RWM.key.keysym = { }\n')
  fp:close()
end

generate_keysym_file(parse_headers())
