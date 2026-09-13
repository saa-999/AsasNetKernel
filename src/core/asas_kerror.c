#include "asas/core/asas_kerror.h"
/*
 * =========================================================================================
 * @RESOLVED   : Thread Safety — applied ASAS_THREAD_LOCAL (2026-09-10)
 * @LOCATION   : asas_last_kerror, asas_last_kerror_msg, asas_last_os_error
 * @DESC       : Each thread now owns an isolated copy of these error variables via
 *               _Thread_local (C11) / __thread (GCC/Clang) / __declspec(thread) (MSVC).
 *               No synchronization required; no runtime overhead.
 * =========================================================================================
 */
ASAS_THREAD_LOCAL int8_t asas_last_kerror = ASAS_SUCCESS;
ASAS_THREAD_LOCAL const char* asas_last_kerror_msg = "Success";
ASAS_THREAD_LOCAL int32_t asas_last_os_error = 0;
