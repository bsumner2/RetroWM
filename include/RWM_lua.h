/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_lua.h
 * 11:50:47 PM | Tuesday | 2nd of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_LUA_H_
#define _RWM_LUA_H_

#include <lua.h>

#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */

/**
 * @brief Initializes the Lua state, binds standard libraries, 
 * injects RWM namespaces, and loads the user's configuration script */
lua_State *RWM_Lua_Init(void);

/**
 * @brief Clean up and close the Lua state on WM shutdown
 * @param L The lua state to close */
void RWM_Lua_Close(lua_State *L);

/**
 * @brief Run Lua callback function registered by user for given key binding.
 * @param L The RWM lua state.
 * @param composite_key Composite key, comprised of modifier and keycode as (modifier<<16)|keycode
 **/
void RWM_Lua_RunKeyCB(lua_State *L, unsigned composite_key);

/**
 * @brief Run window layout manager. (e.g.: tiling layout, etc) */
void RWM_Lua_WindowsLayout_Apply(lua_State *L);

#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_LUA_H_ */
