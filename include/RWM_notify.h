/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_notify.h
 * 7:42:21 AM | Thursday | 4th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_NOTIFY_H_
#define _RWM_NOTIFY_H_


#include <gio/gio.h>
#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */


typedef struct s_RWM_notif_update_opts {
  const char *title, *body;
  GIcon *icon;
} RWM_NotifData_UpdateOpts_t;

typedef enum e_RWM_notif_update_fields {
  RWM_NOTIF_UPDATE_ICON=1,
  RWM_NOTIF_UPDATE_TITLE=2,
  RWM_NOTIF_UPDATE_BODY=4
} RWM_NotifData_UpdateFields_e;

typedef struct s_RWM_notif {
  GNotification *handle;
  char *id;
} RWM_Notif_t;

RWM_Notif_t *RWM_Notif_Init(RWM_Notif_t *dst,
                            const char *notif_id,
                            const char *title,
                            const char *body,
                            GIcon *icon);


unsigned int RWM_Notif_Update(RWM_Notif_t *notif,
                      const RWM_NotifData_UpdateOpts_t *update_opts,
                      unsigned int update_fields);
                      
bool RWM_Notif_Emit(const RWM_Notif_t *notif);

void RWM_Notif_Close(RWM_Notif_t*);




#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_NOTIFY_H_ */
