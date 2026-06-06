/***************************************************
 * Copyright Burt O Sumner ©
 * File: RWM_utils.c
 * 9:15:33 AM | Thursday | 4th of June | 2026
 * All rights reserved. Redistribution is allowed,
 * but this copyright message must remain visible and intact. Thank you.
 ****************************************************/

#include <stdlib.h>
void RWM_CopyStringAndAdvancePtr(char **dest_strp, const char *src_charp) {
  char *dst = *dest_strp;
  for (char c = *src_charp; '\0'!=c; c = *++src_charp) *dst++ = c;
  *dest_strp = dst;
}


char *RWM_StrLDup(const char *__restrict src, size_t *return_len) {
  if (NULL == src)
    return NULL;
  size_t len;
  for (len=0; '\0'!=src[len]; ++len) continue;
  if (!len) {
    if (NULL!=return_len)
      *return_len = 0;
    return NULL;
  }
  char *ret = malloc(sizeof(char)*(len+1));
  ret[len] = '\0';
  if (NULL != return_len)
    *return_len = len;
  for (char *tmp = ret, c = (*tmp = *src); '\0'!=c; c = (*++tmp = *++src))
    continue;
  return ret;
}
