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

RWM_Client_t *RWM_Client_Create(Window app) {
  XWindowAttributes appattr;
  RWM_Client_t *client;
  if (!XGetWindowAttributes(dpy, app, &appattr) || appattr.override_redirect) {
    XMapWindow(dpy, app);
    return NULL;
  }
  client = (RWM_Client_t*)calloc(1, sizeof(RWM_Client_t));
  if (NULL==client) {
    PERRF("Malloc failed. Details: %s\n", strerror(errno));
    exit(EXIT_FAILURE);
  }
  *client = (RWM_Client_t) {
    .app = app,
    .wdth = appattr.width,
    .hght = appattr.height,
    .x = appattr.x,
    .y = appattr.y,
  };
  int fwdth = appattr.width + BORDER_DIM*2,
      fhght = appattr.height + BORDER_DIM*2;
  XSetWindowAttributes fattr;
  fattr.background_pixel = 0xAEAEAE;
  fattr.event_mask = SubstructureRedirectMask|SubstructureNotifyMask|ExposureMask|ButtonPressMask;
  int screen = DefaultScreen(dpy);
  Window frame = client->frame = XCreateWindow(dpy, RootWindow(dpy, screen),
      appattr.x, appattr.y, fwdth, fhght, 0, CopyFromParent, InputOutput,
      CopyFromParent, CWBackPixel|CWEventMask, &fattr);
  XReparentWindow(dpy, app, frame, BORDER_DIM, BORDER_DIM+TOOLBAR_DIM);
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
