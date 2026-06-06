/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_util_macros.h
 * 7:34:12 PM | Sunday | 31st of May | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_UTIL_MACROS_H_
#define _RWM_UTIL_MACROS_H_


#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */


#define DO_PRAGMA(prag) _Pragma(#prag)
#define BUILD_MSG(msg)  \
  DO_PRAGMA(message  \
      "[[Build Message @ Line No. " EXP_TOSTR(__LINE__) "]]: " msg)
#define TODO(task) DO_PRAGMA(message "[[TODO]]: " task)

#define BOOKMARK_WORK()  \
  TODO("Left off here: (Line No. " EXP_TOSTR(__LINE__)")")

#define LSTRLEN(str_literal) ((sizeof(str_literal)/sizeof(char)) - 1)

#define _UNUSED __attribute__ (( unused ))
#define STR(txt) #txt
#define MSTR(m) STR(m)
#define PERRF(fmt, ...) fprintf(stderr, "\x1b[1;31m[" MSTR(PROJ_NAME) " Error]: \x1b[0m " fmt __VA_OPT__ (, __VA_ARGS__))
#define LOGF(fmt, ...) fprintf(stderr, "\x1b[1;34m[" MSTR(PROJ_NAME) " Log]: \x1b[0m " fmt __VA_OPT__ (, __VA_ARGS__))
#define WARNF(fmt, ...) fprintf(stderr, "\x1b[1;33m[" MSTR(PROJ_NAME) " Warning]: \x1b[0m " fmt __VA_OPT__ (, __VA_ARGS__))

#define UNUSED(var1, ...)  \
  (void)var1 __VA_OPT__ (VA_Exp(VA_UNUSED1(__VA_ARGS__)) )
#define VA_UNUSED1(varn, ...)  \
  , (void)varn __VA_OPT__ ( VA_UNUSED2 VA_Prnthsis (__VA_ARGS__))
#define VA_UNUSED2() VA_UNUSED1

#define VA_Exp(...) VA_Exp4(VA_Exp4(VA_Exp4(VA_Exp4(__VA_ARGS__))))
#define VA_Exp4(...) VA_Exp3(VA_Exp3(VA_Exp3(VA_Exp3(__VA_ARGS__))))
#define VA_Exp3(...) VA_Exp2(VA_Exp2(VA_Exp2(VA_Exp2(__VA_ARGS__))))
#define VA_Exp2(...) VA_Exp1(VA_Exp1(VA_Exp1(VA_Exp1(__VA_ARGS__))))
#define VA_Exp1(...) __VA_ARGS__
#define VA_Prnthsis ()


#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_UTIL_MACROS_H_ */
