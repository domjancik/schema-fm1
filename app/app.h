#pragma once
#include "plat.h"
#define APP_NAME "Schéma Sound-1"
#define APP_SPLASH
void app_splash(void);
#define APP_SPLASH_RGB RGB(80, 230, 195)
#define APP_BLOCK 128u
#define APP_SYSEX
int app_sysex(const uint8_t*,uint32_t);
#define APP_OVERLOAD
void app_overload(void);
#define APP_TOUCH
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_BLE, OBJ_BANK, OBJ_NOBJ = OBJ_BANK + 16 };
#define APP_STORE_MAP                                                          \
  {0xFC000u, 0xDC000u, 0xDE000u, 0x97000u, 0x99000u, 0x9b000u, 0x9d000u,       \
   0x9f000u, 0xa1000u, 0xa3000u, 0xa5000u, 0xa7000u, 0xa9000u, 0xab000u,       \
   0xad000u, 0xaf000u, 0xb1000u, 0xb3000u, 0xb5000u}
void app_init(void);
void app_render(int32_t *, uint32_t, uint32_t);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *, const char *);
#define APP_HOST_EXPECT
int app_expect(const char *, int *);
