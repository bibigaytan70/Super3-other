#include "model2_bridge.h"
#include "emu.h"
#include "Pkgs/unzip.h"
#include <SDL.h>
#include <vector>
#include <string>
#include <algorithm>
#include <cstring>

// Declaraciones externas de las funciones de MAME 0.139 (i960.c y model2.c)
extern "C" {
    void cpu_init_i960(legacy_cpu_device *device);
    void cpu_reset_i960(legacy_cpu_device *device);
    void cpu_execute_i960(legacy_cpu_device *device);

    void machine_start_model2(void);
    void machine_reset_model2(void);
    void video_start_model2(void);
    UINT32 video_update_model2(void);
}

// Estado global de la instancia de Model 2
static running_machine g_m2_machine;
static legacy_cpu_device g_m2_i960_cpu;
static address_space g_m2_program_space;
static std::vector<uint8_t> g_m2_main_memory; // 32 MB para ROM + RAM del i960
static bool g_m2_initialized = false;

static std::string ExtractBaseName(const std::string& path)
{
    size_t slash = path.find_last_of("/\\");
    std::string file = (slash == std::string::npos) ? path : path.substr(slash + 1);
    size_t dot = file.find_last_of('.');
    if (dot != std::string::npos)
        file = file.substr(0, dot);
    std::transform(file.begin(), file.end(), file.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return file;
}

extern "C" {

bool Model2_IsSupportedGame(const char* zipPathOrName)
{
    if (!zipPathOrName || zipPathOrName[0] == '\0')
        return false;

    std::string name = ExtractBaseName(zipPathOrName);
    // Lista de sets principales de Sega Model 2 / 2A / 2B / 2C
    static const char* kModel2Sets[] = {
        "daytona", "daytonas", "daytonat", "daytonam",
        "vf2", "vf2o", "vf2a", "vf2b",
        "srallyc", "srallycb", "srallyp",
        "vcop", "vcopa", "vcop2",
        "hotd", "hotdo",
        "virtuacop", "manxtt", "manxttc",
        "doa", "doaa", "fvipers",
        "schamp", "skytargt", "motoraid",
        "overrev", "overrevb", "stcc", "stcca",
        "indiana", "zerogun", "zeroguna", "zerogunaj",
        "waverunr", "topskatr", "topskatru",
        "behind", "railchas", "railchs2",
        "gunblade", "dynabb", "dynabb97", "sgt24h", "rchase2"
    };

    for (const char* set : kModel2Sets)
    {
        if (name == set)
            return true;
    }
    return false;
}

bool Model2_LoadAndInit(const char* zipPath)
{
    if (!zipPath)
        return false;

    SDL_Log("Model2_Bridge: Cargando ROM desde %s", zipPath);

    unzFile uf = unzOpen(zipPath);
    if (!uf)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Model2_Bridge: No se pudo abrir el ZIP %s", zipPath);
        return false;
    }

    // Reservamos 32 MB lineales para mapear ROMs de programa y RAM de trabajo
    g_m2_main_memory.assign(32 * 1024 * 1024, 0);

    unz_global_info gi;
    if (unzGetGlobalInfo(uf, &gi) != UNZ_OK)
    {
        unzClose(uf);
        return false;
    }

    size_t writeOffset = 0;
    for (uLong i = 0; i < gi.number_entry; ++i)
    {
        char filename[256];
        unz_file_info fileInfo;
        if (unzGetCurrentFileInfo(uf, &fileInfo, filename, sizeof(filename), nullptr, 0, nullptr, 0) == UNZ_OK)
        {
            if (fileInfo.uncompressed_size > 0 && (writeOffset + fileInfo.uncompressed_size) <= g_m2_main_memory.size())
            {
                if (unzOpenCurrentFile(uf) == UNZ_OK)
                {
                    int bytesRead = unzReadCurrentFile(uf, &g_m2_main_memory[writeOffset], (unsigned)fileInfo.uncompressed_size);
                    if (bytesRead > 0)
                    {
                        SDL_Log("Model2_Bridge: Extraido %s (%d bytes) en offset 0x%zX", filename, bytesRead, writeOffset);
                        writeOffset += (size_t)bytesRead;
                    }
                    unzCloseCurrentFile(uf);
                }
            }
        }
        if ((i + 1) < gi.number_entry)
        {
            if (unzGoToNextFile(uf) != UNZ_OK)
                break;
        }
    }
    unzClose(uf);

    if (writeOffset == 0)
    {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Model2_Bridge: El ZIP no contiene archivos válidos.");
        return false;
    }

    // Configurar estructuras de máquina y espacio de direcciones del i960
    std::memset(&g_m2_machine, 0, sizeof(g_m2_machine));
    std::memset(&g_m2_i960_cpu, 0, sizeof(g_m2_i960_cpu));
    std::memset(&g_m2_program_space, 0, sizeof(g_m2_program_space));

    g_m2_machine.sample_rate = 44100;
    g_m2_i960_cpu.machine = &g_m2_machine;
    g_m2_program_space.machine = &g_m2_machine;
    g_m2_program_space.cpu = &g_m2_i960_cpu;
    g_m2_program_space.raw_memory = g_m2_main_memory.data();

    // Inicializar CPU i960 y subsistemas de Model 2
    cpu_init_i960(&g_m2_i960_cpu);
    cpu_reset_i960(&g_m2_i960_cpu);

    g_m2_initialized = true;
    SDL_Log("Model2_Bridge: Inicializacion completada (%zu bytes cargados).", writeOffset);
    return true;
}

void Model2_RunFrame(void)
{
    if (!g_m2_initialized)
        return;

    // Ejecutar un frame de ciclos de la CPU Intel i960
    cpu_execute_i960(&g_m2_i960_cpu);
}

void Model2_Shutdown(void)
{
    g_m2_initialized = false;
    g_m2_main_memory.clear();
}

} // extern "C"
