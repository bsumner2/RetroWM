/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_rt.h
 * 11:44:48 PM | Wednesday | 3rd of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_RT_H_
#define _RWM_RT_H_


#include <gio/gio.h>
#include <X11/Xlib.h>
#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */

#include "RWM_types.h"
#include "RWM_util_macros.h"

typedef enum e_RWM_engine_state {
  RWM_STATE_UNINIT=0,
  RWM_STATE_RUNNING,
  RWM_STATE_SHUTDOWN,
  RWM_STATE_RESTARTING
} RWM_EngineState_e;

typedef enum e_RWM_cleanup_flag {
  RWM_SET_STATE_UNINIT=0,
  RWM_CLEANUP_LUA_STATE,
  RWM_CLEANUP_CLIENTLIST,
  RWM_CLEANUP_GLIB_APP_INSTANCE,
  RWM_CLEANUP_X11_CONNECTION,
  /* Sentinel cleanup arg. */
  RWM_CLEANUP_SENTINEL
} RWM_Cleanup_Flag_e;

#ifdef _RWM_RUNTIME_IMPL_
#include "RWM_core.h"
Display *dpy = NULL;
Window root = None;
RWM_EngineState_e rwm_state = RWM_STATE_UNINIT;
RWM_ClientList_t core_clientlist = {NULL, NULL, (size_t)0};
GApplication *rwm_glib_appinstance = NULL;
#else
extern Display *dpy;
extern Window root;
extern RWM_EngineState_e rwm_state;
extern RWM_ClientList_t core_clientlist;
extern GApplication *rwm_glib_appinstance;
#endif

#define RWM_Cleanup_Flags_Build(_1st_flag_name, ...)  (\
  1ULL<<_1st_flag_name  \
  __VA_OPT__ ( | VA_Exp(RWM_Cleanup_Flags_Build_VA1(__VA_ARGS__))))

#define RWM_Cleanup_Flags_All() ((1ULL<<RWM_CLEANUP_SENTINEL)-1)

/**
 * @brief Cleans up all dynamic resources.
 **/
void RWM_Cleanup(unsigned long long int cleanup_flags);

/**
 * @brief Exit function. Takes care of closing resources before calling exit(exit_status).
 * @param exit_status the value passed to exit call at end of this function.
 **/
__attribute__ (( noreturn )) void RWM_Die(int exit_status);

/**
 * @brief Start up all RWM dynamic resources.
 **/
void RWM_Init(void);


#define RWM_Close() RWM_Die(EXIT_SUCCESS)

/**
 * @brief Spawn command represented by array of tokenized arg strings, cmd.
 * @param cmd Null-terminated array of strings, representing the command string
 * tokenized by arg.
 **/
void RWM_Spawn(const char *cmd[]);

/**
 *
 * @brief Main loop for window manager.
 * @return Value of rwm_state at exit: Either RWM_STATE_SHUTDOWN or RWM_STATE_RESTARTING
 **/
int RWM_Mainloop(void);



/* Helper recursion macros for variadic recursive macros */

#define RWM_Cleanup_Flags_Build_VA1(flag_name_n, ...)  \
    1ULL<<flag_name_n  \
    __VA_OPT__ ( | RWM_Cleanup_Flags_Build_VA2 VA_Prnthsis (__VA_ARGS__))
#define RWM_Cleanup_Flags_Build_VA2() RWM_Cleanup_Flags_Build_VA1

#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_RT_H_ */
