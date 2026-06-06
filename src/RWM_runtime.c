/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_runtime.c
 * 9:36:02 PM | Monday | 1st of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#define _RWM_RUNTIME_IMPL_

#include <gio/gio.h>
#include <X11/Xlib.h>
#include <lua.h>

#include <stdio.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>

#include "RWM_lua.h"
#include "RWM_types.h"
#include "RWM_core.h"
#include "RWM_rt.h"
#include "RWM_util_macros.h"


static int Xerror_startCB( _UNUSED Display *d, _UNUSED XErrorEvent *ev);
static void RWM_EvCB_MapRequest(XEvent *ev);
static void RWM_EvCB_UnmapNotify(XEvent *ev);
static void RWM_EvCB_KeyPress(XEvent *ev);
static void RWM_Ev_Route(XEvent *ev, int type);


static lua_State *L = NULL;

void RWM_Ev_Route(XEvent *ev, int type) {
  switch (type) {
  case MapRequest:
    RWM_EvCB_MapRequest(ev);
    break;
  case UnmapNotify:
    RWM_EvCB_UnmapNotify(ev);
    break;
  case KeyPress:
    RWM_EvCB_KeyPress(ev);
    break;
  }
}


int Xerror_startCB( _UNUSED Display *d, _UNUSED XErrorEvent *ev) {
  PERRF("Fatal Error: Another WM is already running on this display.\n");
  exit(1);
  return 0;
}


void RWM_EvCB_MapRequest(XEvent *ev) {
  RWM_Client_t *client = RWM_Client_Create(ev->xmaprequest.window);
  
  if (NULL == client)
    return;

  RWM_Client_Attach(&core_clientlist, client);
}

void RWM_EvCB_UnmapNotify(XEvent *ev) {
  RWM_Client_t *client = RWM_Client_Retrieve(&core_clientlist, ev->xunmap.window);
  if (NULL == client)
    return;
  RWM_Client_Detach(&core_clientlist, client);
  RWM_Client_Destroy(client);
}

void RWM_EvCB_KeyPress(XEvent *ev) {
  lua_Unsigned modifiers = ev->xkey.state&~(LockMask|Mod2Mask),
               keycode = ev->xkey.keycode,
               composite_key;
  if (modifiers&Mod5Mask) {
    modifiers &= ~Mod5Mask;
    modifiers |= Mod1Mask;
  }
  composite_key = (modifiers<<16)|keycode;
  RWM_Lua_RunKeyCB(L, composite_key);
}

/**
 * @brief spawn command represented by array of tokenized arg strings, cmd.
 * @param cmd Null-terminated array of strings, representing the command string
 * tokenized by arg.*/
void RWM_Spawn(const char *cmd[]) {
  struct sigaction sa;
  if (fork() == 0) {
    if (dpy)
      close(ConnectionNumber(dpy));
    setsid();
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sa.sa_handler = SIG_DFL;
    sigaction(SIGCHLD, &sa, NULL);
    execvp((const char*)cmd[0], (char*const*)cmd);
  }
}




__attribute__ (( noreturn )) void RWM_Die(int exit_status) {
  RWM_Cleanup();
  exit(exit_status);
}

void RWM_Cleanup(void) {
  if (NULL!=L)
    RWM_Lua_Close(L);
  RWM_Client_CloseAll(&core_clientlist);
  if (NULL!=rwm_glib_appinstance)
    g_object_unref(rwm_glib_appinstance);
  if (NULL!=dpy) {
    XCloseDisplay(dpy);
  }
}

void RWM_Init(void) {
  g_application_new("retro.wm", G_APPLICATION_DEFAULT_FLAGS);
	g_application_register(rwm_glib_appinstance, NULL, NULL);
  dpy = XOpenDisplay(NULL);
  if (!dpy) {
    PERRF("Cannot open display, '%s'.\n", XDisplayName(NULL));
    RWM_Die(EXIT_FAILURE);
  }
  int scrn = DefaultScreen(dpy);
  root = RootWindow(dpy, scrn);

  XSetErrorHandler(Xerror_startCB);
  XSelectInput(dpy, root, SubstructureRedirectMask
                          | SubstructureNotifyMask
                          | ButtonPressMask);
  L = RWM_Lua_Init();
  if (!L)
    RWM_Die(EXIT_FAILURE);
  rwm_state = RWM_STATE_RUNNING;
}



int RWM_Mainloop(void) {
  XEvent ev;
  XSync(dpy, False);
  while (RWM_STATE_RUNNING == rwm_state) {
    while (g_main_context_pending(NULL)) {
      g_main_context_iteration(NULL, FALSE);
    }
    while (XPending(dpy)) {
      XNextEvent(dpy, &ev);
      RWM_Ev_Route(&ev, ev.type);
    }
  }
  return rwm_state;
}
