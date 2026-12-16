#ifndef MAME_SHIM_EMU_H
#define MAME_SHIM_EMU_H

#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <math.h>
#include <assert.h>

// Tipos de datos estándar de MAME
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
typedef int (*device_irq_callback)(void *device, int irqline);

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

// Estados de líneas de interrupción y tiempo de MAME
enum {
    CLEAR_LINE = 0,
    ASSERT_LINE = 1,
    HOLD_LINE = 2,
    PULSE_LINE = 3
};

#define ATTOTIME_IN_USEC(us) (us)
#define ATTOTIME_IN_MSEC(ms) ((ms) * 1000)

// Identificadores de CPU y constantes de estado de MAME
#define I960 1
enum {
    CPUINFO_INT_FIRST = 0x00000,
    CPUINFO_INT_REGISTER = 0x00100,
    CPUINFO_INT_PC = CPUINFO_INT_REGISTER + 100,
    CPUINFO_INT_SP = CPUINFO_INT_REGISTER + 101,
    CPUINFO_STR_FIRST = 0x10000,
    CPUINFO_STR_NAME = CPUINFO_STR_FIRST + 1,
    CPUINFO_STR_FAMILY = CPUINFO_STR_FIRST + 2,
    CPUINFO_STR_VERSION = CPUINFO_STR_FIRST + 3,
    CPUINFO_STR_SOURCE_FILE = CPUINFO_STR_FIRST + 4,
    CPUINFO_STR_CREDITS = CPUINFO_STR_FIRST + 5,
    CPUINFO_STR_REGISTER = CPUINFO_STR_FIRST + 100,
    CPUINFO_PTR_FIRST = 0x20000,
    CPUINFO_FCT_FIRST = 0x30000,
    CPUINFO_FCT_SET_INFO = CPUINFO_FCT_FIRST + 1,
    CPUINFO_FCT_INIT = CPUINFO_FCT_FIRST + 2,
    CPUINFO_FCT_RESET = CPUINFO_FCT_FIRST + 3,
    CPUINFO_FCT_EXIT = CPUINFO_FCT_FIRST + 4,
    CPUINFO_FCT_EXECUTE = CPUINFO_FCT_FIRST + 5,
    CPUINFO_FCT_BURN = CPUINFO_FCT_FIRST + 6,
    CPUINFO_FCT_DISASSEMBLE = CPUINFO_FCT_FIRST + 7,
    CPUINFO_FCT_READ = CPUINFO_FCT_FIRST + 8,
    CPUINFO_FCT_WRITE = CPUINFO_FCT_FIRST + 9,
    CPUINFO_FCT_READOP = CPUINFO_FCT_FIRST + 10
};

union cpuinfo {
    INT64 i;
    void *p;
    void (*f)(void);
    const char *s;
};

// Estructuras de video y archivos de MAME
struct rectangle {
    int min_x;
    int max_x;
    int min_y;
    int max_y;
};

struct bitmap_t {
    void *base;
    int width;
    int height;
    int rowpixels;
    int bpp;
};

struct mame_file {
    void *handle;
};

struct running_device;

struct running_machine {
    int sample_rate;
    void* driver_data;

    template <typename T = void>
    T* driver_data_ptr() const { return static_cast<T*>(driver_data); }

    running_device* device(const char* tag) const {
        (void)tag;
        return nullptr;
    }
};

struct running_device {
    running_machine* machine;
    void* m_token;
    const void* static_config;
    int m_type;

    int type() const { return m_type; }
    void* token() const { return m_token; }
    const void* baseconfig() const { return static_config; }
};

typedef running_device device_t;
typedef running_device legacy_cpu_device;
typedef running_device timer_device;

#ifdef __cplusplus
template <typename Dest, typename Src>
inline Dest downcast(Src src) {
    return static_cast<Dest>(src);
}
#endif

struct address_space {
    running_machine* machine;
    running_device* cpu;
    UINT8* raw_memory;
};

// Funciones auxiliares de CPU y errores de MAME
static inline offs_t cpu_get_pc(running_device* device) {
    (void)device;
    return 0;
}

static inline void cpu_spinuntil_time(running_device* device, int usec) {
    (void)device;
    (void)usec;
}

static inline void fatalerror(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
}

// Macros de declaración de CPU y drivers de MAME
#define INLINE static inline
#define ATTR_UNUSED __attribute__((unused))
#define DECLARE_LEGACY_CPU_DEVICE(name, basename) void basename##_get_info(void)
#define CPU_INIT(name) void cpu_init_##name(legacy_cpu_device *device)
#define CPU_RESET(name) void cpu_reset_##name(legacy_cpu_device *device)
#define CPU_EXECUTE(name) void cpu_execute_##name(legacy_cpu_device *device)
#define CPU_EXIT(name) void cpu_exit_##name(legacy_cpu_device *device)
#define CPU_SET_INFO(name) void cpu_set_info_##name(legacy_cpu_device *device, UINT32 state, union cpuinfo *info)
#define CPU_GET_INFO(name) void name##_get_info(UINT32 state, union cpuinfo *info)
#define CPU_DISASSEMBLE(name) offs_t cpu_disassemble_##name(legacy_cpu_device *device, char *buffer, offs_t pc, const UINT8 *oprom, const UINT8 *opram, int options)

#define MDRV_MACHINE_START(name) void machine_start_##name(running_machine *machine)
#define MDRV_MACHINE_RESET(name) void machine_reset_##name(running_machine *machine)
#define MDRV_VIDEO_START(name)   void video_start_##name(running_machine *machine)
#define MDRV_VIDEO_UPDATE(name)  UINT32 video_update_##name(running_device *screen, bitmap_t *bitmap, const rectangle *cliprect)

#define MACHINE_START(name) void machine_start_##name(running_machine *machine)
#define MACHINE_RESET(name) void machine_reset_##name(running_machine *machine)
#define VIDEO_START(name)   void video_start_##name(running_machine *machine)
#define VIDEO_UPDATE(name)  UINT32 video_update_##name(running_device *screen, bitmap_t *bitmap, const rectangle *cliprect)
#define NVRAM_HANDLER(name) void nvram_handler_##name(running_machine *machine, mame_file *file, int read_or_write)

// Macros de lectura/escritura de memoria
#define READ8_HANDLER(name)   UINT8 name(const address_space *space, offs_t offset)
#define WRITE8_HANDLER(name)  void name(const address_space *space, offs_t offset, UINT8 data)
#define READ16_HANDLER(name)  UINT16 name(const address_space *space, offs_t offset, UINT16 mem_mask)
#define WRITE16_HANDLER(name) void name(const address_space *space, offs_t offset, UINT16 data, UINT16 mem_mask)
#define READ32_HANDLER(name)  UINT32 name(const address_space *space, offs_t offset, UINT32 mem_mask)
#define WRITE32_HANDLER(name) void name(const address_space *space, offs_t offset, UINT32 data, UINT32 mem_mask)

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
// Alias de acceso a memoria en bus de 32 bits (requeridos por i960.c)
#define memory_read_byte_32le(space, addr)        memory_read_byte_8le((space), (addr))
#define memory_write_byte_32le(space, addr, val)  memory_write_byte_8le((space), (addr), (val))
#define memory_read_word_32le(space, addr)        memory_read_word_16le((space), (addr))
#define memory_write_word_32le(space, addr, val)  memory_write_word_16le((space), (addr), (val))

#endif // MAME_SHIM_EMU_H
