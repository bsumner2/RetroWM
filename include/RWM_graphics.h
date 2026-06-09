/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_graphics.h
 * 2:20:18 PM | Saturday | 6th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_GRAPHICS_H_
#define _RWM_GRAPHICS_H_


#include <gio/gio.h>
#include "RWM_types.h"
#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */

typedef enum e_RWM_gfx_icon_type {
  RWM_GFX_ICON_BY_STD_ID=1,
  RWM_GFX_ICON_BY_IMG_PATH
} RWM_Gfx_Icon_Type_e;

GIcon *RWM_Gfx_Icon_Create(const char*, RWM_Gfx_Icon_Type_e);
void RWM_Gfx_ClientBorder_Redraw(RWM_Client_t *client);

#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_GRAPHICS_H_ */
