/* SPDX-License-Identifier: MPL-2.0 */
#pragma once
#include <stdint.h>
#include "plat.h"
#include "fatfs/ff.h"
#define APP_NAME "TAKT-404"
#define APP_SPLASH
void app_splash(void);
#define APP_OVERLOAD
void app_overload(void);
#define APP_CANVAS_PX (240u * 24u)
#define APP_BLOCK 128u
#define APP_TOUCH
#define APP_TICK
void app_tick(void);
#define APP_USB_ROUTE
#define APP_USB_HOST_NO_RAW
#define APP_USB_HOST_NO_MIDI
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_PREFS31, OBJ_NOBJ };
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0xDE000u}
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_HOST_EXPECT
#ifdef PLAT_HOST
#define APP_HOST_CMD
int app_host_cmd(const char *,const char *,const char *,const char *,const char *);
#endif
int app_expect(const char *s, int *got);
#define APP_FILES
int app_file(uint32_t i, plat_file_info_t *f);
int app_file_read(uint32_t i, uint32_t off, uint8_t *dst, uint32_t n);
int app_file_begin(uint32_t i, uint32_t size);
int app_file_write(uint32_t i, uint32_t off, const uint8_t *src, uint32_t n);
int app_file_commit(uint32_t i, uint32_t size, uint32_t crc);
int app_file_delete(uint32_t i);
int app_file_busy(void);
