/***************************************************
 * Copyright Burt O Sumner ©
 * File: main.c
 * 6:03:14 PM | Sunday | 31st of May | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 **************************************************/


#include <X11/X.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xproto.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>


#include "RWM_util_macros.h"
#include "RWM_rt.h"

#if 0
__attribute__ (( unused ))
static int XerrorCB(_UNUSED Display *d, XErrorEvent *ev) {

  if (ev->error_code == BadWindow 
      || (ev->request_code == X_SetInputFocus && ev->error_code == BadMatch) 
      || (ev->request_code == X_ConfigureWindow && ev->error_code == BadMatch) 
      || (ev->request_code == X_ReparentWindow && ev->error_code == BadWindow)
     ) {
    return 0; 
  }

  PERRF("Fatal Protocol Error (Request Code = %d; Error Code = %d)\n", ev->request_code, ev->error_code);
  return 0;
}

int main(int argc, char *argv[]) {
  UNUSED(argc, argv);
  Window root;
  dpy = XOpenDisplay(NULL);
  if (!dpy) {
    PERRF("Cannot open display, '%s'.\n", XDisplayName(NULL));
  }
  int scrn = DefaultScreen(dpy);
  root = RootWindow(dpy, scrn);
  XSetErrorHandler(Xerror_startCB);
  XSelectInput(dpy, root, SubstructureRedirectMask|SubstructureNotifyMask|ButtonPressMask);
  XSync(dpy, False);
  KeyCode return_key = XKeysymToKeycode(dpy, XK_Return),
          quit_key = XKeysymToKeycode(dpy, XK_q);
  XGrabKey(dpy, return_key, Mod1Mask, root, True, GrabModeAsync, GrabModeAsync);
  XGrabKey(dpy, quit_key, Mod1Mask|ShiftMask, root, True, GrabModeAsync, GrabModeAsync);
  
  const char *xterm_cmd[] = { "/usr/local/bin/st", NULL };
  XEvent ev;
  int running = 1;
  while (running && !XNextEvent(dpy, &ev)) {
    switch (ev.type) {
    case MapRequest:
      printf("RetroWM Ev: MapRequest for Window ID: 0x%lx\n", ev.xmaprequest.window);
      XMapWindow(dpy, ev.xmaprequest.window);
      break;
    case UnmapNotify:
      printf("RetroWM Ev: UnmapNotify received for Window ID: 0x%lx\n", ev.xunmap.window);
      break;
    case KeyPress:
      printf("RetroWM Ev: KeyPress detected. Keycode: %d, Modifiers: %d\n",
          ev.xkey.keycode, ev.xkey.state);
      if (ev.xkey.keycode == return_key && ev.xkey.state & Mod1Mask) {
        printf("RetroWM: Spawning XTerm.\n");
        spawn(xterm_cmd);
      } else if (ev.xkey.keycode == quit_key && ev.xkey.state&Mod1Mask && ev.xkey.state&ShiftMask) {
        running = 0;
      }
      break;
    case ButtonPress:
      printf("RetroWM Ev: ButtonPress at (%d, %d)\n", ev.xbutton.x, ev.xbutton.y);
      break;
    }
  }
  XCloseDisplay(dpy);
  printf("RetroWM: Exited cleanly.\n");
  return 0;
}
#else


int main(int argc, char **argv) {
  UNUSED(argc, argv);
  /* 1. Fire up the layout engines and subsystems */
  RWM_Init();

  /* 2. Block and pump the X11 event switch matrix */
  RWM_Mainloop();
  unsigned exit_state = rwm_state;
  /* 3. Execution drops here naturally if rwm_state != RWM_STATE_RUNNING.
   * We execute a complete, safe reclamation of all system memory. */
  RWM_Cleanup(RWM_Cleanup_Flags_All());

  /* 4. Evaluate the exit condition post-cleanup */
  if (RWM_STATE_RESTARTING == exit_state) {
    fprintf(stderr, "[RetroWM]: Re-executing binary engine image...\n");
    
    /* Swap the process out with a fresh instance, re-loading config.lua */
    execvp(argv[0], argv);
    
    /* If execvp hits this line, the system call failed to execute */
    perror("RetroWM critical in-place reload failure");
    return EXIT_FAILURE;
  }

  fprintf(stderr, "[RetroWM]: Graceful shutdown completed.\n");
  return EXIT_SUCCESS;
}

#endif
