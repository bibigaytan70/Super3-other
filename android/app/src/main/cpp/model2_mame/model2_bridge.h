
#bool M2_LoadRomZip(const char* zipPath);
#void M2_RunFrame(uint32_t* framebufferARGB, int width, int height);
#void M2_UpdateInputs(uint32_t buttons, float steer, float throttle, float brake);
#void M2_Shutdown();

#ifndef MODEL2_BRIDGE_H
#define MODEL2_BRIDGE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Inicializa el emulador y carga el archivo ZIP de la ROM
bool M2_InitAndLoadZip(const char* zipPath, const char* gameName);

// Ejecuta un fotograma (1/60s) y escribe los píxeles en formato ARGB (496x384)
void M2_RunFrame(uint32_t* outPixelsARGB, int width, int height);

// Actualiza controles táctiles/físicos
void M2_SetInputs(uint32_t buttonsMask, float steer, float throttle, float brake);

// Libera memoria al cerrar
void M2_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif // MODEL2_BRIDGE_H
