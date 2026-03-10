/******************************************************************************
 * @file     cc.h
 * @brief    lwIP platform-specific compiler and architecture settings
 * @note     For ARM Cortex-M with KEIL/ARM Compiler
 *****************************************************************************/
#ifndef LWIP_ARCH_CC_H
#define LWIP_ARCH_CC_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* Compiler hints for packing structures */
#define PACK_STRUCT_FIELD(x)    x
#define PACK_STRUCT_STRUCT      __attribute__((packed))
#define PACK_STRUCT_BEGIN
#define PACK_STRUCT_END

/* Platform specific diagnostic output */
#define LWIP_PLATFORM_DIAG(x)   do { printf x; } while(0)
#define LWIP_PLATFORM_ASSERT(x) do { printf("Assertion \"%s\" failed at line %d in %s\n", \
                                     x, __LINE__, __FILE__); while(1); } while(0)

/* Define random number generator if needed */
#define LWIP_RAND()             ((u32_t)rand())

/* Endianness */
#define BYTE_ORDER              LITTLE_ENDIAN

/* Types based on stdint.h - let lwIP's arch.h define these */
/* These are now defined in lwip/arch.h, so we don't redefine them here */

/* System protection type for NO_SYS=1 configuration */
typedef int sys_prot_t;

/* Printf formatters for lwIP types */
#ifndef X8_F
#define X8_F  "02x"
#endif
#ifndef U16_F
#define U16_F "u"
#endif
#ifndef S16_F
#define S16_F "d"
#endif
#ifndef X16_F
#define X16_F "x"
#endif
#ifndef U32_F
#define U32_F "u"
#endif
#ifndef S32_F
#define S32_F "d"
#endif
#ifndef X32_F
#define X32_F "x"
#endif
#ifndef SZT_F
#define SZT_F "uz"
#endif

/* Compiler hints for optimizations */
#ifndef LWIP_NOASSERT
#define LWIP_ERROR(message, expression, handler) do { if (!(expression)) { \
  LWIP_PLATFORM_ASSERT(message); handler;}} while(0)
#else
#define LWIP_ERROR(message, expression, handler) do { if (!(expression)) { \
  handler;}} while(0)
#endif

#endif /* LWIP_ARCH_CC_H */
