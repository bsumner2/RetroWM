/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_notify.c
 * 7:42:35 AM | Thursday | 4th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <gio/gio.h>
#include "RWM_rt.h"
#include "RWM_utils.h"
#include "glib-object.h"
#include "RWM_notify.h"

void RWM_Notif_Set_Icon(GNotification *notif, const RWM_NotifIcon_t *ico){

  if (NULL == ico || NULL == notif)
    return;
  GIcon *icon = NULL;
  GFile *gfp;
  switch (ico->type) {
  case RWM_NOTIF_ICO_THEMED_NAME:
    icon = g_themed_icon_new(ico->id);
    break;
  case RWM_NOTIF_ICO_IMG_PATH:
    gfp = g_file_new_for_path(ico->id);
    if (NULL == gfp)
      break;
    icon = g_file_icon_new(gfp);
    g_object_unref(gfp);
    break;
  case RWM_NOTIF_ICO_NONE:
    break;
  }
  if (NULL != icon) {
    g_notification_set_icon(notif, icon);
    g_object_unref(icon);
  }
}

RWM_Notif_t *RWM_Notif_Init(RWM_Notif_t *notif_dst,
                    const char *notif_id,
                    const char *title,
                    const char *body,
                    const RWM_NotifIcon_t *ico) {
  if (NULL == notif_dst)
    return NULL;
  GNotification *notif = g_notification_new(title);
  if (NULL == notif)
    return NULL;
  g_notification_set_body(notif, body);
  RWM_Notif_Set_Icon(notif, ico);
  *notif_dst = (RWM_Notif_t) {
    .handle = notif,
    .id = RWM_StrDup(notif_id)
  };
  return notif_dst;
}

bool RWM_Notif_Emit(const RWM_Notif_t *notif) {
  if (NULL == notif)
    return false;
  if (NULL == notif->handle)
    return false;
  g_application_send_notification(rwm_glib_appinstance,
      notif->id,
      notif->handle);
  return true;
}

void RWM_Notif_Close(RWM_Notif_t *notif) {
  if (NULL != notif->handle) {
    g_object_unref(notif->handle);
    notif->handle = NULL;
  }
  if (NULL!=notif->id) {
    free(notif->id);
    notif->id = NULL;
  }
}

unsigned int RWM_Notif_Update(RWM_Notif_t *notif,
                      const RWM_NotifData_UpdateOpts_t *update_opts,
                      unsigned int update_fields) {
  if (NULL == notif || NULL== update_opts)
    return 0;
  GNotification *handle = notif->handle;
  if (NULL == handle)
    return 0;
  unsigned int ret = 0, type;
  const char *opt;
  opt = update_opts->body;
  if ((RWM_NOTIF_UPDATE_BODY&update_fields) && NULL != opt) {
    g_notification_set_body(handle, opt);
    ret |= RWM_NOTIF_UPDATE_BODY;
  }
  opt = update_opts->title;
  if ((RWM_NOTIF_UPDATE_TITLE&update_fields) && NULL != opt) {
    g_notification_set_title(handle, opt);
    ret |= RWM_NOTIF_UPDATE_TITLE;
  }
  opt = update_opts->icon.id;
  type = update_opts->icon.type;
  if ((RWM_NOTIF_UPDATE_ICON&update_fields)
      && RWM_NOTIF_ICO_NONE!=type
      && NULL != opt) {
    GIcon *icon;
    if (RWM_NOTIF_ICO_IMG_PATH == type) {
      GFile *gfp = g_file_new_for_path(opt);
      if (NULL == gfp) {
        icon = NULL;
      } else {
        icon = g_file_icon_new(gfp);
        g_object_unref(gfp);
      }
    } else if (RWM_NOTIF_ICO_THEMED_NAME == type) {
      icon = g_themed_icon_new(opt);
    } else {
      icon = NULL;
    }
    if (NULL != icon) {
      g_notification_set_icon(handle, icon);
      g_object_unref(icon);
      ret |= RWM_NOTIF_UPDATE_ICON;
    }
  }
  return ret;
}
