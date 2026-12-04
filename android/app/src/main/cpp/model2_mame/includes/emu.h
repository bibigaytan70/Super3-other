#ifndef MAME_SHIM_EMU_H
#define MAME_SHIM_EMU_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

// Tipos de datos estándar de MAME 0.139
typedef uint8_t  UINT8;
typedef int8_t   INT8;
typedef uint16_t UINT16;
typedef int16_t  INT16;
typedef uint32_t UINT32;
typedef int32_t  INT32;
typedef uint64_t UINT64;
typedef int64_t  INT64;

typedef UINT32 offs_t;
typedef UINT8  byte;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

// Macros básicos de MAME
#define INLINE static inline
#define ATTR_UNUSED __attribute__((unused))
#define MDRV_MACHINE_START(name) void machine_start_##name(void)
#define MDRV_MACHINE_RESET(name) void machine_reset_##name(void)
#define MDRV_VIDEO_START(name)   void video_start_##name(void)
#define MDRV_VIDEO_UPDATE(name)  UINT32 video_update_##name(void)

// Estructuras simuladas mínimas
typedef struct _running_machine {
    int sample_rate;
    void* driver_data;
} running_machine;

typedef struct _address_space {
    running_machine* machine;
} address_space;

#endif // MAME_SHIM_EMU_H

