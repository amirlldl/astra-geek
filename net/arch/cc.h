#pragma once
#include <stdint.h>
#define LWIP_NO_INTTYPES_H 1
#define LWIP_NO_UNISTD_H 1
#define LWIP_NO_CTYPE_H 1
#define LWIP_PLATFORM_DIAG(x) ((void)0)
#define LWIP_PLATFORM_ASSERT(x) ((void)0)
uint32_t random32(void);
#define LWIP_RAND() random32()
#define PACK_STRUCT_STRUCT __attribute__((packed))
