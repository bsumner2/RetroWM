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

typedef enum e_RWM_client_mvrs_opts {
  RWM_CLIENT_MOVE=1,
  RWM_CLIENT_RESIZE=2
} RWM_Client_MoveResize_Opts_e;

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

bool RWM_Client_IsActive(RWM_ClientList_t *list, RWM_Client_t *client);

RWM_Client_t *RWM_Client_Attach(RWM_ClientList_t *list, RWM_Client_t *client);
void RWM_Client_Detach(RWM_ClientList_t *list, RWM_Client_t *client);

void RWM_Client_Focus(RWM_ClientList_t *list, RWM_Client_t *client);

/**
 * @brief Shift focus by cycling thru clients, which are ordered by 
 * most recently focused.
 * @param list List of clients for given dpy
 * @param cycle_amt How far thru client list to cycle. 
 * Can be positive or negative. Use negative to cycle clients by order of
 * most recently-focused -> less recently-focused.
 * focused client, and positive to cycle clients by order of
 * least recently-focused -> more recently-focused.
 * */
void RWM_Client_ShiftFocus(RWM_ClientList_t *list, int cycle_amt);

void RWM_Client_CloseAll(RWM_ClientList_t *list);


int RWM_Client_Opt_MoveResize(RWM_Client_t *client, int x, int y, int w, int h, unsigned opts);

#define RWM_Client_MoveResize(client, x, y, w, h) RWM_Client_Opt_MoveResize(client, x, y, w, h, RWM_CLIENT_MOVE|RWM_CLIENT_RESIZE)
#define RWM_Client_Move(client, x, y) RWM_Client_Opt_MoveResize(client, x, y, 0, 0, RWM_CLIENT_MOVE)
#define RWM_Client_Resize(client, w, h) RWM_Client_Opt_MoveResize(client, 0, 0, w, h, RWM_CLIENT_RESIZE)
#define RWM_Client_Scale(client, df_wdth_multiplier, df_hght_multiplier)  \
  RWM_Client_Opt_MoveResize(client, 0, 0, (int)((client)->wdth*(df_wdth_multiplier)), (int)((client)->hght*(df_hght_multiplier)), RWM_CLIENT_RESIZE)
#define RWM_Client_FixedScale(client, df_multiplier)  \
  RWM_Client_Opt_MoveResize(client, 0, 0, (int)((client)->wdth*(df_multiplier)), (int)((client)->hght*(df_multiplier)), RWM_CLIENT_RESIZE)

void RWM_Window_Close(Window);


#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_CORE_H_ */
