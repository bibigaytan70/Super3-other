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

// Estructuras de video básicas de MAME 0.139 (necesarias para poly.h y model2.c)
typedef struct _rectangle rectangle;
struct _rectangle
{
    int min_x;
    int max_x;
    int min_y;
    int max_y;
};

typedef struct _bitmap_t bitmap_t;
struct _bitmap_t
{
    void *base;
    int width;
    int height;
    int rowpixels;
    int bpp;
};

// Estructuras simuladas de dispositivos y máquina de MAME
typedef struct _running_machine {
    int sample_rate;
    void* driver_data;
} running_machine;

typedef struct _running_device {
    running_machine* machine;
    void* token;
    const void* static_config;
} running_device;

typedef running_device device_t;
typedef running_device legacy_cpu_device;
typedef running_device timer_device;

typedef struct _address_space {
    running_machine* machine;
    running_device* cpu;
    UINT8* raw_memory; // Puntero directo al bloque de memoria de Model 2
} address_space;

// Macros de declaración de CPU y drivers de MAME 0.139
#define INLINE static inline
#define ATTR_UNUSED __attribute__((unused))
#define DECLARE_LEGACY_CPU_DEVICE(name, basename) void basename##_get_info(void)
#define CPU_INIT(name) void cpu_init_##name(legacy_cpu_device *device)
#define CPU_RESET(name) void cpu_reset_##name(legacy_cpu_device *device)
#define CPU_EXECUTE(name) void cpu_execute_##name(legacy_cpu_device *device)
#define CPU_GET_INFO(name) void name##_get_info(void)

#define MDRV_MACHINE_START(name) void machine_start_##name(void)
#define MDRV_MACHINE_RESET(name) void machine_reset_##name(void)
#define MDRV_VIDEO_START(name)   void video_start_##name(void)
#define MDRV_VIDEO_UPDATE(name)  UINT32 video_update_##name(void)

// Macros de lectura/escritura de memoria
#define READ8_HANDLER(name)   UINT8 name(const address_space *space, offs_t offset)
#define WRITE8_HANDLER(name)  void name(const address_space *space, offs_t offset, UINT8 data)
#define READ16_HANDLER(name)  UINT16 name(const address_space *space, offs_t offset, UINT16 mem_mask)
#define WRITE16_HANDLER(name) void name(const address_space *space, offs_t offset, UINT16 data, UINT16 mem_mask)
#define READ32_HANDLER(name)  UINT32 name(const address_space *space, offs_t offset, UINT32 mem_mask)
#define WRITE32_HANDLER(name) void name(const address_space *space, offs_t offset, UINT32 data, UINT32 mem_mask)

// Funciones puente de acceso a memoria para CPU i960 y Model 2 (conectadas en poly_bridge.cpp)
#ifdef __cplusplus
extern "C" {
#endif

UINT8  memory_read_byte_8le(const address_space *space, offs_t address);
void   memory_write_byte_8le(const address_space *space, offs_t address, UINT8 data);
UINT16 memory_read_word_16le(const address_space *space, offs_t address);
void   memory_write_word_16le(const address_space *space, offs_t address, UINT16 data);
UINT32 memory_read_dword_32le(const address_space *space, offs_t address);
void   memory_write_dword_32le(const address_space *space, offs_t address, UINT32 data);
UINT16 memory_decrypted_read_word(const address_space *space, offs_t address);
UINT32 memory_decrypted_read_dword(const address_space *space, offs_t address);
UINT8  memory_raw_read_byte(const address_space *space, offs_t address);
UINT16 memory_raw_read_word(const address_space *space, offs_t address);
UINT32 memory_raw_read_dword(const address_space *space, offs_t address);

#ifdef __cplusplus
}
#endif

#endif // MAME_SHIM_EMU_H
