/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_core.c
 * 12:44:47 AM | Monday | 1st of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <X11/X.h>
#include <X11/Xlib.h>
#include <lua.h>
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "RWM_types.h"
#include "RWM_util_macros.h"
#include "RWM_core.h"

#define BORDER_DIM 6
#define TOOLBAR_DIM 24

extern Display *dpy;
static unsigned toolbar_dim, border_dim, frame_color;

RWM_Client_t *RWM_Client_Create(Window app) {
  XWindowAttributes app_attr;
  XSetWindowAttributes set_attr;
  RWM_Client_t *client;
  Window frame;
  int screen, fwdth, fhght;
  if (!XGetWindowAttributes(dpy, app, &app_attr) || app_attr.override_redirect) {
    XMapWindow(dpy, app);
    return NULL;
  }
  client = (RWM_Client_t*)calloc(1, sizeof(RWM_Client_t));
  if (NULL==client) {
    PERRF("Malloc failed. Details: %s\n", strerror(errno));
    exit(EXIT_FAILURE);
  }
  fwdth = app_attr.width + BORDER_DIM*2,
  fhght = app_attr.height + BORDER_DIM + TOOLBAR_DIM;
  *client = (RWM_Client_t) {
    .app = app,
    .wdth = fwdth,
    .hght = fhght,
    .x = app_attr.x,
    .y = app_attr.y,
  };
  set_attr.background_pixel = 0xAEAEAE;
  set_attr.event_mask = SubstructureRedirectMask|SubstructureNotifyMask|ExposureMask|ButtonPressMask;
  screen = DefaultScreen(dpy);
  frame = client->frame = XCreateWindow(dpy, RootWindow(dpy, screen),
      app_attr.x, app_attr.y, fwdth, fhght, 0, CopyFromParent, InputOutput,
      CopyFromParent, CWBackPixel|CWEventMask, &set_attr);
  XReparentWindow(dpy, app, frame, BORDER_DIM, TOOLBAR_DIM);
  XMapWindow(dpy, frame);
  XMapWindow(dpy, app);
  return client;
}



RWM_Client_t *RWM_Client_Attach(RWM_ClientList_t *list, RWM_Client_t *client) {
  RWM_Client_t *const OLD_TAIL = list->tail;
  if (NULL==client)
    return NULL;

  client->nxt = NULL;
  client->prev = OLD_TAIL;
  
  if (NULL == OLD_TAIL) {
    assert(0 == list->nmemb);
    assert(NULL == list->head);
    list->tail = list->head = client;
    list->nmemb = 1;
    return client;
  }

  OLD_TAIL->nxt = client;
  list->tail = client;
  ++list->nmemb;
  return client;
}

RWM_Client_t *RWM_Client_Retrieve(RWM_ClientList_t *list, Window app_id) {
  for (RWM_Client_t *client = list->head; NULL!=client; client = client->nxt)
    if (app_id == client->app) return client; 
    else continue;

  return NULL;
}

bool RWM_Client_IsActive(RWM_ClientList_t *list, RWM_Client_t *client) {
  for (RWM_Client_t *tmp = list->head; NULL!=tmp; tmp = tmp->nxt)
    if (client==tmp)
      return true;
  return false;
}

void RWM_Client_Destroy(RWM_Client_t *client) {
  XDestroyWindow(dpy, client->frame);
  free(client);
}

void RWM_Client_Detach(RWM_ClientList_t *list, RWM_Client_t *client) {
  RWM_Client_t *cur,
           *const ORIG_HEAD = list->head,
           *const ORIG_TAIL = list->tail;
  if (1>=list->nmemb) {
#ifdef _RWM_DEBUG_BUILD_
    assert(ORIG_HEAD==ORIG_TAIL && 0!=list->nmemb && ORIG_HEAD==client);
#endif  /* _RWM_DEBUG_BUILD_ */
    list->head = list->tail = NULL;
    list->nmemb = 0;
    return;
  }
#ifdef _RWM_DEBUG_BUILD_
  for (cur=ORIG_HEAD; NULL!=cur; cur = cur->nxt) {
    if (cur == client)
      break;
  }
  assert(NULL!=cur);
#endif  /* _RWM_DEBUG_BUILD_ */
  if (ORIG_HEAD == client) {
    list->head = cur = client->nxt;
    cur->prev = NULL;
    --list->nmemb;
  } else if (ORIG_TAIL == client) {
    list->tail = cur = client->prev;
    cur->nxt = NULL;
    --list->nmemb;
  } else {
    cur = client->nxt;
    cur = cur->prev = client->prev;
    cur->nxt = client->nxt;
    --list->nmemb;
  }
}

void RWM_Window_Close(Window target_app) {
  Atom *protocols;
  const Atom WM_DELETE_WINDOW = XInternAtom(dpy, "WM_DELETE_WINDOW", False);
  const Atom WM_PROTOCOLS = XInternAtom(dpy, "WM_PROTOCOLS", False);
  int ct = 0;
  Bool supports_delete = False;

  if (XGetWMProtocols(dpy, target_app, &protocols, &ct)) {
    for (int i=0; ct > i; ++i) {
      if (WM_DELETE_WINDOW!=protocols[i])
        continue;
      supports_delete = True;
      break;
    }
    XFree(protocols);
  }
  if (!supports_delete) {
    XKillClient(dpy, target_app);
    XFlush(dpy);
    return;
  }
  XEvent ev = {
    .xclient = {
      .type = ClientMessage,
      .window = target_app,
      .message_type = WM_PROTOCOLS,
      .format = 32,
      .data = {
        .l = {
          [0] = (long)WM_DELETE_WINDOW,
          [1] = CurrentTime
        }
      }
    }
  };
  XSendEvent(dpy, target_app, False, NoEventMask, &ev);
  XFlush(dpy);
}

int RWM_Client_Opt_MoveResize(RWM_Client_t *client, int x, int y, int w, int h, unsigned opts) {
  if (!opts)
    return 0;
  if (opts&~(RWM_CLIENT_MOVE|RWM_CLIENT_RESIZE))
    return -1;
  if (RWM_CLIENT_RESIZE&opts) {
    if (BORDER_DIM*2 >= w || BORDER_DIM+TOOLBAR_DIM >= h) {
      WARNF("New dims are too small to fit into frame. Refusing to resize.\n"
          "\x1b[1;34m[Details]:\x1b[0m"
          "\n\t\x1b[3;35mWidth dim:\x1b[0m %s\x1b[0m"
          "\n\t\x1b[3;35mHeight dim:\x1b[0m %s\x1b[0m\n",
          (BORDER_DIM*2 >=w ? "\x1b[1;31m <= border dimensions" 
                            : "\x1b[1;33m > border dimensions"),
          (TOOLBAR_DIM+BORDER_DIM >=h 
                            ? "\x1b[1;31m <= toolbar + border dimensions"
                            : "\x1b[1;33m > toolbar + border dimensions"));
      return -1;
    }
    if (RWM_CLIENT_MOVE&opts) {
      XMoveResizeWindow(dpy, client->frame, x, y, w, h);
      XResizeWindow(dpy, client->app, w-BORDER_DIM*2, h-BORDER_DIM-TOOLBAR_DIM);
      client->x = x, client->y = y;
    } else {
      XResizeWindow(dpy, client->frame, w, h);
      XResizeWindow(dpy, client->app, w-BORDER_DIM*2, h-BORDER_DIM-TOOLBAR_DIM);
    }
    client->wdth = w, client->hght = h;
  } else {
#ifdef _RWM_DEBUG_BUILD_
    assert(RWM_CLIENT_MOVE&opts);
#endif  /* Debug-only code */
    XMoveWindow(dpy, client->frame, x, y);
    client->x = x, client->y = y;
  }
  XFlush(dpy);
  return 0;
}

void RWM_Client_Focus(RWM_ClientList_t *list, RWM_Client_t *client) {
  if (NULL == client) return;
  RWM_Client_Detach(list, client);
  RWM_Client_Attach(list, client);

  XRaiseWindow(dpy, client->frame);
  XSetInputFocus(dpy, client->app, RevertToPointerRoot, CurrentTime);
  XFlush(dpy);
}

void RWM_Client_ShiftFocus(RWM_ClientList_t *list, int magnitude) {
  RWM_Client_t *cur;
  const int DIR = magnitude%list->nmemb;
  if (0==DIR)
    return;
  if (0 > DIR) {
    cur = list->tail;
    for (int i=0; NULL!=cur && DIR < i; --i) {
      cur = cur->prev;
    }
  } else {
    cur = list->head;
    for (int i=1; NULL!=cur && DIR > i; ++i) {
      cur = cur->nxt;
    }
  }
#ifdef _RWM_DEBUG_BUILD_
  assert(NULL!=cur);
#endif  /* Debug-only code */
  RWM_Client_Focus(list, cur);
}

void RWM_Client_CloseAll(RWM_ClientList_t *list) {
  size_t nmemb = 0;
  for (RWM_Client_t *tmp, *client = list->head; NULL!=client; client = tmp) {
    ++nmemb;
    tmp = client->nxt;
    free(client);
  }
  if (list->nmemb!=nmemb) {
    PERRF("Discrepancy between number of clients removed from LL (%zu),\n"
        "and number of clients LL says it contains (%zu).\n",
        nmemb, list->nmemb);
  }
  *list = (RWM_ClientList_t) {
    NULL, NULL, (size_t)0
  };
}
