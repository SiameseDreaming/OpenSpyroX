#ifndef OPENSPYROX_XBOX_STATUS_GPUSTAT_H
#define OPENSPYROX_XBOX_STATUS_GPUSTAT_H
#include <stdint.h>

/* Diagnostic-only PS1 GPUSTAT shadow. This is NOT a functional GPU. */
#define XBOX_status_GPUSTAT_ADDR 0x1F801814u
#define XBOX_status_GPUSTAT_RESET 0x14802000u
uint32_t xbox_status_gp1_access_count(void);
uint32_t xbox_status_gp1_shadow_value(void);
int xbox_status_gp1_shadow_changed(void);
#endif
