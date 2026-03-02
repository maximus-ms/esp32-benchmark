#pragma once

#include "bench_config.h"
#include "soc/soc_caps.h"

#if SOC_WIFI_SUPPORTED
void bench_wifi_start(const bench_profile_t *profile);
void bench_wifi_stop(void);
#else
static inline void bench_wifi_start(const bench_profile_t *profile) { (void)profile; }
static inline void bench_wifi_stop(void) {}
#endif
