/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_lua.c
 * 11:49:44 PM | Tuesday | 2nd of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <X11/Xlib.h>
#include <assert.h>
#include <stdio.h>

#include <lualib.h>
#include <lauxlib.h>
#include <lua.h>
#include <X11/X.h>
#include <X11/keysym.h>
#include <stdlib.h>
#include <string.h>

#include "RWM_graphics.h"
#include "RWM_util_macros.h"
#include "RWM_utils.h"
#include "RWM_lua.h"
#include "RWM_rt.h"
#include "RWM_notify.h"
#include "RWM_core.h"

extern Display *dpy;

typedef struct s_RWM_symmap {
  const char *name;
  unsigned long int value;
} RWM_Lua_UintMap_t;

typedef luaL_Reg RWM_Lua_CFunctionMap_t;

typedef enum e_registry_idx {
  RWM_LREG_IDX_BINDINGS=1,
  RWM_LREG_IDX_KEYCODE_NAMES
} RWM_RegistryIdx_e;

// Helper functions for setup of lua state
static void RWM_Lua_MapToTable_UInt(lua_State *L, const RWM_Lua_UintMap_t *syms);
static void RWM_Lua_MapToTable_CFunction(lua_State *L, const RWM_Lua_CFunctionMap_t *syms);
static char *RWM_Lua_Config_GetPath(size_t *return_len);
static void RWM_Lua_SetupConfig(lua_State *L);
static char *RWM_Lua_BindingToString(lua_State *L, unsigned composite_key);

// Key binding RWM.key Lua CFunction(s)
static int RWM_Lua_KeyBind(lua_State *L);

// Notification RWM.notification Lua CFunction(s)
static int RWM_Lua_NotifCreate(lua_State *L);

// General RWM.fn Lua CFunctions
static int RWM_Lua_FnSpawn(lua_State *L);
static int RWM_Lua_FnQuit(lua_State *L);
static int RWM_Lua_FnRestart(lua_State *L);

// Window management RWM.window Lua CFunctions
static int RWM_Lua_WindowClose(lua_State *L);
static int RWM_Lua_WindowCycle(lua_State *L);

// Notification data type RWM.Handles.Notification Functions.
static void RWM_Lua_Notif_RegisterAPI(lua_State *L);
static int RWM_Lua_NotifGarbageCollect(lua_State *L);
static int RWM_Lua_NotifDisplay(lua_State *L);
static int RWM_Lua_NotifUpdate(lua_State *L);

// Icon data type RWM.Handles.Graphics.Icon Functions
static void RWM_Lua_Icon_RegisterAPI(lua_State *L);
static int RWM_Lua_IconCreate(lua_State *L);
static int RWM_Lua_IconGarbageCollect(lua_State *L);


static const RWM_Lua_CFunctionMap_t notif_map[] = {
  { "display", RWM_Lua_NotifDisplay},
  { "update", RWM_Lua_NotifUpdate},
  { NULL, NULL }
};

static const RWM_Lua_CFunctionMap_t fn_map[] = {
  { "spawn", RWM_Lua_FnSpawn },
  { "quit", RWM_Lua_FnQuit },
  { "restart", RWM_Lua_FnRestart },
  { NULL, NULL }
};

static const RWM_Lua_CFunctionMap_t window_map[] = {
  { "close", RWM_Lua_WindowClose },
  { "cycle", RWM_Lua_WindowCycle },
  { NULL, NULL }
};

static const RWM_Lua_UintMap_t modifier_map[] = {
  {"Shift",   ShiftMask},
  {"Control", ControlMask},
  {"Alt",    Mod1Mask},
  {"ScrLck",    Mod3Mask},
  {"Super",    Mod4Mask},
  {NULL, 0} /* Sentinel to mark the end of the loop */
};

static const RWM_Lua_UintMap_t keysym_map[] = {
  {"XK_Return",    XK_Return},
  {"XK_Escape",    XK_Escape},
  {"XK_Tab",       XK_Tab},
  {"XK_Space",     XK_space},
  {"XK_BackSpace", XK_BackSpace},
  {"XK_Comma", XK_comma},
  {"XK_Semicolon", XK_semicolon},
  {"XK_Period", XK_period},
  {"XK_Equal", XK_equal},
  {"XK_Hyphen", XK_hyphen},
  
  /* Core Alphanumerics */
  {"XK_a", XK_a}, {"XK_b", XK_b}, {"XK_c", XK_c}, {"XK_d", XK_d},
  {"XK_e", XK_e}, {"XK_f", XK_f}, {"XK_g", XK_g}, {"XK_h", XK_h},
  {"XK_i", XK_i}, {"XK_j", XK_j}, {"XK_k", XK_k}, {"XK_l", XK_l},
  {"XK_m", XK_m}, {"XK_n", XK_n}, {"XK_o", XK_o}, {"XK_p", XK_p},
  {"XK_q", XK_q}, {"XK_r", XK_r}, {"XK_s", XK_s}, {"XK_t", XK_t},
  {"XK_u", XK_u}, {"XK_v", XK_v}, {"XK_w", XK_w}, {"XK_x", XK_x},
  {"XK_y", XK_y}, {"XK_z", XK_z},

  /* Top Row Numbers */
  {"XK_0", XK_0}, {"XK_1", XK_1}, {"XK_2", XK_2}, {"XK_3", XK_3},
  {"XK_4", XK_4}, {"XK_5", XK_5}, {"XK_6", XK_6}, {"XK_7", XK_7},
  {"XK_8", XK_8}, {"XK_9", XK_9},
  
  {NULL, 0} /* Sentinel */
};




/**
 * @brief Maps values in array of RWM_UintMap_t to k,v pairs in table at top of
 * Lua Stack, where k is a string and v is an unsigned integer.
 * @brief Lua state whose stack top has table we want to map these kv pairs to.
 * @brief NULL-terminated array of k,v pairs.
 * */
void RWM_Lua_MapToTable_UInt(lua_State *L, const RWM_Lua_UintMap_t *syms) {
  for (RWM_Lua_UintMap_t cur = *syms; NULL!=cur.name; cur = *++syms) {
    lua_pushstring(L, cur.name);
    lua_pushinteger(L, (lua_Integer)cur.value);
    lua_settable(L, -3);
  }
}


/**
 * @brief Maps values in array of RWM_CFunctionMap_t to k,v pairs in table at top
 * of Lua Stack, where k is a string and v is a Lua C Function.
 * @brief Lua state whose stack top has table we want to map these kv pairs to.
 * @brief NULL-terminated array of k,v pairs.
 * */
void RWM_Lua_MapToTable_CFunction(lua_State *L, 
                                  const RWM_Lua_CFunctionMap_t *syms) {
  for (RWM_Lua_CFunctionMap_t cur = *syms; NULL!=cur.name; cur = *++syms) {
    lua_pushstring(L, cur.name);
    lua_pushcfunction(L, cur.func);
    lua_settable(L, -3);
  }
}



int RWM_Lua_KeyBind(lua_State *L) {
  luaL_checkinteger(L, 1);
  luaL_checkinteger(L, 2);
  luaL_checktype(L, 3, LUA_TFUNCTION);
  lua_rawgeti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_BINDINGS);
  assert(lua_type(L, -1)==LUA_TTABLE);
  static_assert(sizeof(lua_Integer) >= 4);
  unsigned int modifiers = lua_tointeger(L, 1),
               keysym = lua_tointeger(L, 2),
               keycode = XKeysymToKeycode(dpy, keysym);
  lua_rawgeti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_KEYCODE_NAMES);
  lua_pushstring(L, XKeysymToString(keysym));
  lua_rawseti(L, -2, keycode);
  lua_pop(L, 1);

  // Base binding
  XGrabKey(dpy, keycode, modifiers,
      root, True, GrabModeAsync, GrabModeAsync);
  // Mirrored bindings for each possible combo of state of Mod2Mask and LockMask
  // which represent state of Num Lock and Caps Lock, respectively
  XGrabKey(dpy, keycode, modifiers|Mod2Mask,
      root, True, GrabModeAsync, GrabModeAsync);
  XGrabKey(dpy, keycode, modifiers|LockMask,
      root, True, GrabModeAsync, GrabModeAsync);
  XGrabKey(dpy, keycode, modifiers|LockMask|Mod2Mask,
      root, True, GrabModeAsync, GrabModeAsync);
  if (modifiers&Mod1Mask) {  // Also make mirrored bindings for Mod5Mask, if
                             // param1 (modifiers) has Mod1Mask set.
    unsigned int alt_gr_mod = (modifiers&~Mod1Mask)|Mod5Mask;
    XGrabKey(dpy, keycode, alt_gr_mod,
        root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(dpy, keycode, alt_gr_mod|Mod2Mask,
        root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(dpy, keycode, alt_gr_mod|LockMask,
        root, True, GrabModeAsync, GrabModeAsync);
    XGrabKey(dpy, keycode, alt_gr_mod|LockMask|Mod2Mask,
        root, True, GrabModeAsync, GrabModeAsync);
  }
  lua_Integer composite_key = (((lua_Integer)modifiers)<<16)|keycode;
  lua_pushvalue(L, 3);
  lua_rawseti(L, -2, composite_key);
  lua_pop(L, 1);
  return 0;
}

int RWM_Lua_FnSpawn(lua_State *L) {
  luaL_checktype(L, 1, LUA_TTABLE);
  lua_Integer argv_len = luaL_len(L, 1);
  if (0 == argv_len) {
    return 0;
  }
  const char *argv[argv_len+1];
  for (lua_Integer i=1; argv_len >= i; ++i) {
    lua_rawgeti(L, 1, i);
    if (!lua_isstring(L, -1)) {
      PERRF("RWM.fn.spawn error: Element at index %lld is not a valid string.\n", (long long int)i);
      lua_pop(L, (int)i);
      return luaL_error(L, "RWM.fn.spawn: all elements in argv array must be strings.");
    }
    argv[i-1] = (const char*)lua_tostring(L, -1);
  }
  argv[argv_len] = NULL;
  RWM_Spawn(argv);
  return 0;
}


int RWM_Lua_FnQuit(_UNUSED lua_State *L) {
  rwm_state = RWM_STATE_SHUTDOWN;

  XEvent wake_ev = { .type = ClientMessage };
  wake_ev.xclient.window = root;
  wake_ev.xclient.message_type = XInternAtom(dpy, "RWM_WAKEUP", False);
  wake_ev.xclient.format = 32;

  XSendEvent(dpy, root, False, NoEventMask, &wake_ev);
  XFlush(dpy);
  return 0;
}

int RWM_Lua_FnRestart(_UNUSED lua_State *L) {
  rwm_state = RWM_STATE_RESTARTING;
  XEvent wake_ev = { .type = ClientMessage };
  wake_ev.xclient.window = root;
  wake_ev.xclient.message_type = XInternAtom(dpy, "RWM_WAKEUP", False);
  wake_ev.xclient.format = 32;

  XSendEvent(dpy, root, False, NoEventMask, &wake_ev);
  XFlush(dpy);

  return 0;
}

int RWM_Lua_WindowClose(_UNUSED lua_State *L) {
  if (NULL == core_clientlist.tail) {
    return 0;
  }
  RWM_Window_Close(core_clientlist.tail->app);
  return 0;
}

int RWM_Lua_WindowCycle(lua_State *L) {
  if (1>=core_clientlist.nmemb)
    return 0;
  luaL_checkinteger(L, 1);
  RWM_Client_t *cur;
  const int DIR = lua_tointeger(L, 1)%core_clientlist.nmemb;
  if (0==DIR)
    return 0;
  if (0 > DIR) {
    cur = core_clientlist.tail;
    for (int i=0; NULL!=cur && DIR < i; --i) {
      cur = cur->prev;
    }
  } else {
    cur = core_clientlist.head;
    for (int i=1; NULL!=cur && DIR > i; ++i) {
      cur = cur->nxt;
    }
  }
  if (NULL==cur) {
    return 0;
  }
  
  RWM_Client_Detach(&core_clientlist, cur);
  RWM_Client_Attach(&core_clientlist, cur);

  XRaiseWindow(dpy, cur->frame);
  XSetInputFocus(dpy, cur->app, RevertToPointerRoot, CurrentTime);
  XFlush(dpy);
  return 0;
}

int RWM_Lua_IconGarbageCollect(lua_State *L) {
  GIcon **icon = (GIcon**)luaL_checkudata(L, 1, "RWM.Handles.Graphics.Icon");
  if (NULL==*icon)
    return 0;
  g_object_unref(*icon);
  *icon = NULL;
  return 0;
}

int RWM_Lua_IconCreate(lua_State *L) {
  const char *id_or_path = luaL_checkstring(L, 1);
  RWM_Gfx_Icon_Type_e type = luaL_checkinteger(L, 2);
  GIcon **ico_p, *ico = RWM_Gfx_Icon_Create(id_or_path, type);
  if (NULL == ico)
    return luaL_error(L, 
        "RWM.graphics.icon.create: Failed to create icon with given params:\n\t"
        "id = %s\n\ttype = %s\n",
        id_or_path, 
        RWM_GFX_ICON_BY_STD_ID==type 
          ? "RWM.graphics.icon.StandardIconByName"
          : (RWM_GFX_ICON_BY_IMG_PATH==type 
                ? "RWM.graphics.icon.ImageIconByPath"
                : "[UNDEFINED]"));
  ico_p = (GIcon**)lua_newuserdata(L, sizeof(void*));
  *ico_p = ico;
  luaL_setmetatable(L, "RWM.Handles.Graphics.Icon");
  return 1;
}


int RWM_Lua_NotifGarbageCollect(lua_State *L) {
  RWM_Notif_t *notif = (RWM_Notif_t*)luaL_checkudata(L, 1, "RWM.Handles.Notification");
  RWM_Notif_Close(notif);
  return 0;
}

int RWM_Lua_NotifCreate(lua_State *L) {
  const char *id = NULL, *title = NULL, *body = NULL;
  GIcon **ico = NULL;
  if (LUA_TNIL != lua_type(L, 1)) {
    id = luaL_checkstring(L, 1);
  }
  if (LUA_TNIL != lua_type(L, 2)) {
    title = luaL_checkstring(L, 2);
  }
  if (LUA_TNIL != lua_type(L, 3)) {
    body = luaL_checkstring(L, 3);
  }
  if (LUA_TNIL != lua_type(L, 4)) {
    ico = luaL_checkudata(L, 4, "RWM.Handles.Graphics.Icon");
    if (NULL == *ico) {
      WARNF("RWM.notification.create(...): Failed to set icon for notification created "
          "because handle for icon given was uninitialized.\n");
    }
  }
  RWM_Notif_t *notif = lua_newuserdata(L, sizeof(RWM_Notif_t));
  if (NULL == RWM_Notif_Init(notif, id, title, body, *ico)) {
    lua_pop(L, 1);
    return luaL_error(L, "RWM.notification.create: Failed to create "
        "notification.\nInternal call to RWM_Notif_Init(&notif, id, title, "
        "body, ico) has failed.\n");
  }
  luaL_setmetatable(L, "RWM.Handles.Notification");
  return 1;
}

int RWM_Lua_NotifDisplay(lua_State *L) {
  RWM_Notif_t *notif
    = (RWM_Notif_t*)luaL_checkudata(L, 1, "RWM.Handles.Notification");
  RWM_Notif_Emit(notif);
  return 0;
}

int RWM_Lua_NotifUpdate(lua_State *L) {
  RWM_Notif_t *notif 
    = (RWM_Notif_t*)luaL_checkudata(L, 1, "RWM.Handles.Notification");
  RWM_NotifData_UpdateOpts_t opts = {0};
  RWM_NotifData_UpdateFields_e fields = 0;
  if (NULL == notif->handle)
    return luaL_error(L, "Notification handle has no valid notif instance.");
  if (LUA_TNIL != lua_type(L, 2)) {
    opts.title = luaL_checkstring(L, 2);
    fields |= RWM_NOTIF_UPDATE_TITLE;
  }
  if (LUA_TNIL != lua_type(L, 3)) {
    opts.body = luaL_checkstring(L, 3);
    fields |= RWM_NOTIF_UPDATE_BODY;
  }
  if (LUA_TNIL != lua_type(L, 4)) {
    GIcon **icon = luaL_checkudata(L, 4, "RWM.Handles.Graphics.Icon");
    if (*icon == NULL) {
      WARNF("RWM.Handles.Notification:update(...) call failed to update icon "
          "because icon given is uninitialized.\n");
    } else {
      opts.icon = *icon;
      fields |= RWM_NOTIF_UPDATE_ICON;
    }
  }
  const RWM_NotifData_UpdateFields_e FIELDS_UPDATED 
    = RWM_Notif_Update(notif, &opts, fields);
  if (FIELDS_UPDATED != fields) {
    WARNF("In Lua Function \x1b[1;34mRWM\x1b[0m.Handles.Notification:\x1b[3;36m"
        "update\x1b[0m(\x1b[2mtitle:=\x1b[0m\x1b[1;33m%s\x1b[0m, \x1b[2mbody:="
        "\x1b[0m\x1b[1;33m%s\x1b[0m, \x1b[2micon:=\x1b[0m\x1b[1;33m%s\x1b[0m)"
        ":\n\tDidn't update all fields requested:\n",
        fields&RWM_NOTIF_UPDATE_TITLE ? opts.title : "NIL", 
        fields&RWM_NOTIF_UPDATE_BODY ? opts.body : "NIL",
        fields&RWM_NOTIF_UPDATE_ICON ? "(Icon Handle)" : "NIL");
    unsigned diff = FIELDS_UPDATED^fields;
    if (diff&RWM_NOTIF_UPDATE_TITLE) {
      fprintf(stderr, "\t\tFailed to update \x1b[1mtitle\x1b[0m.\n");
    }
    if (diff&RWM_NOTIF_UPDATE_BODY) {
      fprintf(stderr, "\t\tFailed to update \x1b[1mbody\x1b[0m.\n");
    }
    if (diff&RWM_NOTIF_UPDATE_ICON) {
      fprintf(stderr, "\t\tFailed to update \x1b[1micon\x1b[0m.\n");
    }
  }
  return 0;

}

char *RWM_Lua_Config_GetPath(size_t *return_len) {
  static const char *ENVS[][2] = {
    { "XDG_CONFIG_HOME", "%s/RWM" },
    { "HOME", "%s/.config/RWM" },
    { "USER", "/home/%s/.config/RWM" }
  };
  static const int ENVS_COUNT = sizeof(ENVS)/sizeof(*ENVS);
  const char *env;
  char *ret;
  ssize_t len;
  for (int i = 0; ENVS_COUNT>i; ++i) {
    env = getenv(ENVS[i][0]);
    if (NULL == env || '\0' == env[0])
      continue;
    len = snprintf(NULL, 0, ENVS[i][1], env);
    if (0 > len) {
      continue;
    }
    ret = malloc(sizeof(char)*(len+1));
    snprintf(ret, len+1, ENVS[i][1], env);
    if (NULL != return_len) {
      *return_len = len;
    }
    return ret;
  }
  return NULL;
}


void RWM_Lua_SetupConfig(lua_State *L) {
  const char *og_pkg_path;
  char *config_path;
  size_t config_path_len;

  luaL_openlibs(L);

  config_path = RWM_Lua_Config_GetPath(&config_path_len);
  if (NULL == config_path) {
    RWM_Die(EXIT_FAILURE);
  }
  LOGF("Stack depth \x1b[3mBEFORE\x1b[23m pushing _G.package to top with "
      "\x1b[1;35mlua_getglobal\x1b[0m(\x1b[1;32mL\x1b[0m, \x1b[1;36m\"package\""
      "\x1b[0m): \x1b[1;31m%d\x1b[0m\n", lua_gettop(L));
  lua_getglobal(L, "package");
  LOGF("Stack depth \x1b[3mAFTER\x1b[23m \x1b[1;35mlua_getglobal\x1b[0m: "
      "\x1b[1;31m%d\x1b[0m\n", lua_gettop(L));
  int pkg_tp = lua_type(L, -1);
  LOGF("Type of var at top of stack: \x1b[1;31m%s\x1b[0m\n", 
      lua_typename(L, pkg_tp));
  if (LUA_TTABLE!=pkg_tp) {
    PERRF("\x1b[1;35mlua_getglobal\x1b[0m(\x1b[1;32mL\x1b[0m, \x1b[1;36m"
        "\"package\"\x1b[0m) did not yield a table.\n");
    RWM_Die(EXIT_FAILURE);
  }
  lua_getfield(L, -1, "path");
  og_pkg_path = lua_tostring(L, -1);
  {
    ssize_t full_path_len;
    full_path_len = snprintf(NULL, 0, 
        "%s/?.lua;%s/?/init.lua;" 
        PREFIX "/share/RWM/lua/?.lua;"
        PREFIX "/share/RWM/lua/?/init.lua;./lua/?.lua;./lua/?/init.lua;" "%s", 
        config_path, config_path, og_pkg_path);
    if (0 > full_path_len) {
      PERRF("Failed to resolve path to RWM user config.\n");
      free(config_path);
      RWM_Die(EXIT_FAILURE);
    }
    char new_pkg_path[full_path_len+1];
    snprintf(new_pkg_path, full_path_len+1,
        "%s/?.lua;%s/?/init.lua;" 
        PREFIX "/share/RWM/lua/?.lua;"
        PREFIX "/share/RWM/lua/?/init.lua;./lua/?.lua;./lua/?/init.lua;" "%s", 
        config_path, config_path, og_pkg_path);

    lua_pushstring(L, new_pkg_path);
    lua_setfield(L, -3, "path");
    lua_pop(L, 2);
  }
  {
    
    ssize_t file_path_buflen = config_path_len + sizeof("/config.lua");
    char target_config_file[file_path_buflen];
    snprintf(target_config_file, file_path_buflen, "%s/config.lua", config_path);
    if (LUA_OK!=luaL_dofile(L, target_config_file)) {
      PERRF("Failed to execute configuration script '%s'\n\t"
          "\x1b[1;31m[Reason]:\x1b[0m %s\n", target_config_file, lua_tostring(L, -1));
      lua_pop(L, 1);
      free(config_path);
      RWM_Die(EXIT_FAILURE);
    }
  }
  
  free(config_path);
}



void RWM_Lua_Icon_RegisterAPI(lua_State *L) {
  luaL_newmetatable(L, "RWM.Handles.Graphics.Icon");
  lua_pushliteral(L, "__gc");
  lua_pushcfunction(L, RWM_Lua_IconGarbageCollect);
  lua_settable(L, -3);
  lua_pop(L, 1);
}

void RWM_Lua_Notif_RegisterAPI(lua_State *L) {
  luaL_newmetatable(L, "RWM.Handles.Notification");
  lua_pushliteral(L, "__gc");
  lua_pushcfunction(L, RWM_Lua_NotifGarbageCollect);
  lua_settable(L, -3);
  lua_pushliteral(L, "__index");
  lua_newtable(L);
  RWM_Lua_MapToTable_CFunction(L, notif_map);
  lua_settable(L, -3);
  lua_pop(L, 1);
}


char *RWM_Lua_BindingToString(lua_State *L, unsigned composite_key) {
  const char *keycode_name = NULL;
  char *ret, *rp;
  unsigned int modifiers = (composite_key>>16)&0xFFFF,
               keycode = composite_key&0xFFFF;
  int rstrlen = LSTRLEN("<>+"), modct = 0;
  for (int i = 0; NULL!=modifier_map[i].name; ++i) {
    if (modifiers&modifier_map[i].value) {
      rstrlen += strlen(modifier_map[i].name);
      ++modct;
    }
  }
  if (0==modct)
    rstrlen += LSTRLEN("NO MODIFIERS");
  else if (1<modct)
    rstrlen+=modct-1;
  lua_rawgeti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_KEYCODE_NAMES);
  lua_rawgeti(L, -1, keycode);
  if (LUA_TSTRING!=lua_type(L, -1)) {
    lua_pop(L, 2);  // Pop nil yielded from 
                    // REGISTRY[RWM_LREG_IDX_KEYCODE_NAMES][keycode], and the
                    // actual REGISTRY[RWM_LREG_IDX_KEYCODE_NAMES] table 
                    // off stack
    rstrlen += LSTRLEN("0x0000");
  } else {
    size_t keycode_name_len;
    keycode_name = lua_tolstring(L, -1, &keycode_name_len);
    rstrlen += keycode_name_len;
    lua_pop(L, 2);  // Pop string yielded from
                    // REGISTRY[RWM_LREG_IDX_KEYCODE_NAMES][keycode], and the
                    // actual REGISTRY[RWM_LREG_IDX_KEYCODE_NAMES] table 
                    // off stack
  }
  ret = rp = malloc(sizeof(char)*(rstrlen+1));
  if (NULL == ret)
    return NULL;

  *rp++ = '<';
  if (1>=modct) {
    if (0==modct) {
      RWM_CopyStringAndAdvancePtr(&rp, "NO MODIFIERS");
    } else {
      for (int i = 0; NULL!=modifier_map[i].name; ++i) 
        if (modifiers&modifier_map[i].value) {
          RWM_CopyStringAndAdvancePtr(&rp, modifier_map[i].name);
          break;
        }
    }
  } else {
    for (int i = 0; NULL!=modifier_map[i].name; ++i) {
      if (!(modifiers&modifier_map[i].value))
        continue;
      --modct;
      RWM_CopyStringAndAdvancePtr(&rp, modifier_map[i].name);
      if (0 >= modct)
        break;
      *rp++ = '+';
    }
  }
  *rp++ = '>';
  *rp++ = '+';
  
  if (NULL==keycode_name) {
    snprintf(rp, sizeof("0x0000"), "0x%04X", keycode);
  } else {
    RWM_CopyStringAndAdvancePtr(&rp, keycode_name);
    *rp = '\0';
  }
  
  return ret;
  
  

}

void RWM_Lua_RunKeyCB(lua_State *L, unsigned composite_key) {
  lua_rawgeti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_BINDINGS);
  lua_rawgeti(L, -1, composite_key);
  if (LUA_TFUNCTION!=lua_type(L, -1)) {
    char *binding = RWM_Lua_BindingToString(L, composite_key);
    if (NULL == binding) {
      PERRF("Failed to find lua callback function for key binding 0x%08X\n",
          composite_key);
    } else {
      PERRF("Failed to find Lua callback function for key binding, %s\n",
          binding);
      free(binding);
    }
    RWM_Die(EXIT_FAILURE);
  }
  if (LUA_OK!=lua_pcall(L, 0, 0, 0)) {

    char *binding = RWM_Lua_BindingToString(L, composite_key);
    if (NULL==binding) {
      PERRF("Error running lua callback function for key binding 0x%08X\n", composite_key);
    } else {
      PERRF("Failed to find Lua callback function for key binding, %s\n",
          binding);
      free(binding);
    }
    RWM_Die(EXIT_FAILURE);
  }
}


lua_State *RWM_Lua_Init(void) {
  lua_State *L = luaL_newstate();
  if (NULL==L) {
    PERRF("Failed to open a new Lua runtime state.\n");
    return NULL;
  }

  lua_newtable(L);
  lua_rawseti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_BINDINGS); 

  lua_newtable(L);
  lua_rawseti(L, LUA_REGISTRYINDEX, RWM_LREG_IDX_KEYCODE_NAMES);

  lua_newtable(L);  // RWM table
  lua_newtable(L);  // RWM.key subtable

  lua_newtable(L);  // RWM.key.keysym subtable
  RWM_Lua_MapToTable_UInt(L, keysym_map);
  lua_setfield(L, -2, "keysym");

  lua_newtable(L);
  RWM_Lua_MapToTable_UInt(L, modifier_map);
  lua_setfield(L, -2, "modifier");
  
  lua_pushliteral(L, "bind");
  lua_pushcfunction(L, RWM_Lua_KeyBind);
  lua_settable(L, -3);

  lua_setfield(L, -2, "key");
  

  lua_newtable(L);  // RWM.fn subtable
  RWM_Lua_MapToTable_CFunction(L, fn_map);
  lua_setfield(L, -2, "fn");

  lua_newtable(L);  // RWM.window subtable
  RWM_Lua_MapToTable_CFunction(L, window_map);
  lua_setfield(L, -2, "window");

  lua_newtable(L);  // RWM.notification
  
  lua_pushliteral(L, "create");
  lua_pushcfunction(L, RWM_Lua_NotifCreate);
  lua_settable(L, -3);

  lua_setfield(L, -2, "notification");


  lua_newtable(L);  // RWM.graphics

  lua_newtable(L);  // RWM.graphics.icon

  lua_newtable(L);  // RWM.graphics.icon.type

  lua_pushliteral(L, "StandardIconByName");
  lua_pushinteger(L, RWM_GFX_ICON_BY_STD_ID);
  lua_settable(L, -3);

  lua_pushliteral(L, "ImageIconByPath");
  lua_pushinteger(L, RWM_GFX_ICON_BY_IMG_PATH);
  lua_settable(L, -3);

  lua_setfield(L, -2, "type");

  lua_pushliteral(L, "create");
  lua_pushcfunction(L, RWM_Lua_IconCreate);
  lua_settable(L, -3);
  
  lua_setfield(L, -2, "icon");
  lua_setfield(L, -2, "graphics");



  lua_setglobal(L, "RWM");  // Set global table to global Lua var, RWM
  
  RWM_Lua_Notif_RegisterAPI(L);
  RWM_Lua_Icon_RegisterAPI(L);
  RWM_Lua_SetupConfig(L);
  return L;
}



void RWM_Lua_Close(lua_State *L) {
  lua_close(L);
}
