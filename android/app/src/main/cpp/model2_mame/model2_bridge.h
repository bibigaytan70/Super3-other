#ifndef MODEL2_BRIDGE_H
#define MODEL2_BRIDGE_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool Model2_IsSupportedGame(const char* zipPathOrName);
bool Model2_LoadAndInit(const char* zipPath);
void Model2_RunFrame(void);
void Model2_Shutdown(void);

#ifdef __cplusplus
}
#endif

#endif // MODEL2_BRIDGE_H
