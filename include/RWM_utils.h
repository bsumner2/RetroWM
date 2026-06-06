/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_utils.h
 * 9:16:01 AM | Thursday | 4th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#ifndef _RWM_UTILS_H_
#define _RWM_UTILS_H_


#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif  /* CXX Name mangler guard */

void RWM_CopyStringAndAdvancePtr(char **dest_strp, const char *src_charp);
char *RWM_StrLDup(const char *__restrict src, size_t *return_len);

#define RWM_StrDup(src) RWM_StrLDup(src, NULL)

#ifdef __cplusplus
}
#endif  /* CXX Name mangler guard */


#endif  /* _RWM_UTILS_H_ */
