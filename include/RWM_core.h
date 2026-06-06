/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_core.h
 * 7:33:22 PM | Sunday | 31st of May | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_CORE_H_
#define _RWM_CORE_H_


#include <X11/X.h>
#include <X11/Xlib.h>

#include "RWM_types.h"
#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */

struct s_RWM_client {
  Window app, frame;
  int x, y, wdth, hght;
  struct s_RWM_client *prev, *nxt;
};
struct s_RWM_client_ll {
  RWM_Client_t *head, *tail;
  size_t nmemb;
};

RWM_Client_t *RWM_Client_Create(Window app);
void RWM_Client_Destroy(RWM_Client_t *client);
RWM_Client_t *RWM_Client_Retrieve(RWM_ClientList_t *list, Window app_id);

RWM_Client_t *RWM_Client_Attach(RWM_ClientList_t *list, RWM_Client_t *client);
void RWM_Client_Detach(RWM_ClientList_t *list, RWM_Client_t *client);

void RWM_Client_CloseAll(RWM_ClientList_t *list);


void RWM_Window_Close(Window);


#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_CORE_H_ */
