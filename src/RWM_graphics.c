/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_graphics.c
 * 2:20:27 PM | Saturday | 6th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/
#include "RWM_graphics.h"
#include "RWM_core.h"
#include "RWM_rt.h"

GIcon *RWM_Gfx_Icon_Create(const char *id_or_path, RWM_Gfx_Icon_Type_e type) {
  if (NULL == id_or_path)
    return NULL;
  switch (type) {
  case RWM_GFX_ICON_BY_STD_ID:
    return g_themed_icon_new(id_or_path);
  case RWM_GFX_ICON_BY_IMG_PATH:
    break;
  default:
    return NULL;
  }
  GFile *gfp = g_file_new_for_path(id_or_path);
  if (NULL == gfp)
    return NULL;
  GIcon *icon = g_file_icon_new(gfp);
  g_object_unref(gfp);
  return icon;
}


void RWM_Gfx_ClientBorder_Redraw(RWM_Client_t *client) {
  if (NULL == client)
    return;
  if (client->app==None)
    return;
  XSetWindowBackground(dpy, client->frame, 0xAEAEAE);
  XClearWindow(dpy, client->frame);
  XFlush(dpy);
}

