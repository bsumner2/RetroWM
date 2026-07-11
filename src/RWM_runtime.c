/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_runtime.c
 * 9:36:02 PM | Monday | 1st of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <X11/X.h>
#include <assert.h>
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
static int RWM_XIO_FatalErrorHandler(_UNUSED Display *d);
static void RWM_EvCB_MapRequest(XEvent *ev);
static void RWM_EvCB_UnmapNotify(XEvent *ev);
static void RWM_EvCB_KeyPress(XEvent *ev);
static int RWM_Ev_Route(XEvent *ev, int type);

static int ev_status;

static lua_State *L = NULL;

enum e_RWM_xevent_status {
  RWM_XEV_FAILURE_STATE=-1,
  RWM_XEV_NO_STATUS,
  RWM_XEV_MAP_CHANGE,
};

int RWM_Ev_Route(XEvent *ev, int type) {
  enum e_RWM_xevent_status status = RWM_XEV_NO_STATUS;
  switch (type) {
  case MapRequest:
    status = RWM_XEV_MAP_CHANGE;
    RWM_EvCB_MapRequest(ev);
    break;
  case UnmapNotify:
    status = RWM_XEV_MAP_CHANGE;
    RWM_EvCB_UnmapNotify(ev);
    break;
  case KeyPress:
    RWM_EvCB_KeyPress(ev);
    break;
  }
  return (int)status;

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
  
  XRaiseWindow(dpy, client->frame);
  XSetInputFocus(dpy, client->app, RevertToPointerRoot, CurrentTime);
}

void RWM_EvCB_UnmapNotify(XEvent *ev) {
  RWM_Client_t *client = RWM_Client_Retrieve(&core_clientlist, ev->xunmap.window);
  if (NULL == client)
    return;
  RWM_Client_Detach(&core_clientlist, client);
  RWM_Client_Destroy(client);
  if (0 < core_clientlist.nmemb) {
    client = core_clientlist.tail;
    XRaiseWindow(dpy, client->frame);
    XSetInputFocus(dpy, client->app, RevertToPointerRoot, CurrentTime);
  } else {
    XSetInputFocus(dpy, root, RevertToPointerRoot, CurrentTime);
  }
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

int RWM_XIO_FatalErrorHandler(_UNUSED Display *d) {
  // DO NOT call XCloseDisplay or any Xlib functions here. The socket is dead.
  
  // Clean up non-OS managed resources if you have any (e.g., persistent state)
  // For example, closing Lua is fine because it doesn't touch X11:
  RWM_Cleanup(RWM_Cleanup_Flags_Build(RWM_CLEANUP_LUA_STATE, RWM_CLEANUP_GLIB_APP_INSTANCE));
  fprintf(stderr, "RWM: X server connection lost (Xephyr closed?). Exiting cleanly.\n");
  
  // Exit immediately. The OS will clean up the heap, GLib, and the LL.
  _exit(EXIT_FAILURE); 
}


__attribute__ (( noreturn )) void RWM_Die(int exit_status) {
  RWM_Cleanup(RWM_Cleanup_Flags_All());
  exit(exit_status);
}

void RWM_Cleanup(unsigned long long int cleanup_flags) {
  unsigned long long int curflag;
  cleanup_flags &= RWM_Cleanup_Flags_All();
  for (RWM_Cleanup_Flag_e f = (RWM_Cleanup_Flag_e)0
      ; RWM_CLEANUP_SENTINEL > f && 0ULL != cleanup_flags
      ; ++f) {
    curflag = 1ULL<<f;
    if (0ULL == (curflag&cleanup_flags))
      continue;
    cleanup_flags ^= curflag;
    switch (f) {
    case RWM_SET_STATE_UNINIT:
      rwm_state = RWM_STATE_UNINIT;
      continue;
    case RWM_CLEANUP_LUA_STATE:
      if (NULL == L)
        continue;
      RWM_Lua_Close(L);
      L = NULL;
      continue;
    case RWM_CLEANUP_CLIENTLIST:
      if ((size_t)0 == core_clientlist.nmemb) {
#ifdef _RWM_DEBUG_BUILD_
        assert(NULL == core_clientlist.head && NULL == core_clientlist.tail);
#endif
        continue;
      }
      RWM_Client_CloseAll(&core_clientlist);
      continue;
    case RWM_CLEANUP_GLIB_APP_INSTANCE:
      if (NULL == rwm_glib_appinstance)
        continue;
      g_object_unref(rwm_glib_appinstance);
      rwm_glib_appinstance = NULL;
      continue;
    case RWM_CLEANUP_X11_CONNECTION:
      if (NULL == dpy) {
#ifdef _RWM_DEBUG_BUILD_
        assert(None == root);
#endif
        continue;
      }
      XCloseDisplay(dpy);
      dpy = NULL;
      root = None;
      continue;
    case RWM_CLEANUP_SENTINEL:
      return;
    }
  }
}

void RWM_Init(void) {
  rwm_glib_appinstance = g_application_new("retro.wm", G_APPLICATION_DEFAULT_FLAGS);
  if (NULL == rwm_glib_appinstance)
    RWM_Die(EXIT_FAILURE);

	g_application_register(rwm_glib_appinstance, NULL, NULL);
  dpy = XOpenDisplay(NULL);
  if (NULL == dpy) {
    PERRF("Cannot open display, '%s'.\n", XDisplayName(NULL));
    RWM_Die(EXIT_FAILURE);
  }
  XSetIOErrorHandler(RWM_XIO_FatalErrorHandler);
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
/*    while (g_main_context_pending(NULL)) {
      g_main_context_iteration(NULL, FALSE);
    } */
    while (XPending(dpy)) {
      XNextEvent(dpy, &ev);
      if (!ev_status) {
        ev_status = RWM_Ev_Route(&ev, ev.type);
      }
      if (0 > ev_status) {
        RWM_Die(EXIT_FAILURE);
      }
    }
    if (RWM_XEV_MAP_CHANGE == ev_status) {
      RWM_Lua_WindowsLayout_Apply(L);
      ev_status = RWM_XEV_NO_STATUS;
    }
  }
  return rwm_state;
}
