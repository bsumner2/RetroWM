/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_keysym_lookup.c
 * 3:15:43 PM | Friday | 12th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <X11/Xlib.h>
#include <stdlib.h>
#include <string.h>

#include "RWM_util_macros.h"
#define _RWM_KEYSYM_LOOKUP_SRC_IMP_
#include "RWM_xf86_keysym_map.h"

int RWM_String_Map_Cmp(const void *str, const void *map) {
  return strcmp((const char*)str, ((const RWM_KeySymMap_t*)map)->name);
}
KeySym RWM_StringToKeySym(const char *__restrict s) {
  if (!strncmp(s, "XK_", LSTRLEN("XK_"))) {
    return XStringToKeysym(&s[LSTRLEN("XK_")]);
  }
  const RWM_KeySymMap_t *map_ent 
    = bsearch((const void*)s,
              RWM_xf86_keysym_map,
              RWM_XF86_KEYSYM_MAP_NMEMB,
              sizeof(RWM_KeySymMap_t),
              RWM_String_Map_Cmp);
  if (NULL != map_ent) {
    return map_ent->sym;
  } else {
    return NoSymbol;
  }
}

#undef _RWM_XF86_KEYSYM_DEF_H_
