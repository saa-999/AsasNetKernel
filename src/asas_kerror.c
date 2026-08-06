#include "asas_kerror.h"
/*
 * =========================================================================================
 * @TODO       : [CRITICAL ARCHITECTURE FIX REQUIRED] - Thread Safety
 * @LOCATION   : asas_last_kerror, asas_last_kerror_msg, asas_last_os_error
 * @ISSUE      : Race Condition in Global Error State
 * @DESC       : Kernel error variables are currently defined as global state. 
 *               In a multi-threaded network polling architecture (epoll/wepoll), 
 *               concurrent threads encountering errors will concurrently overwrite 
 *               these variables. This causes race conditions and returns entirely 
 *               invalid error contexts to upper layers.
 * @RESOLUTION : Refactor these variables to be thread-local immediately. 
 *               Use '_Thread_local' (C11 standard) or '__thread' (GCC/Clang extension) 
 *               to enforce strict thread-safe error isolation.
 * =========================================================================================
 */
int8_t asas_last_kerror = ASAS_SUCCESS;
const char* asas_last_kerror_msg = "Success";
