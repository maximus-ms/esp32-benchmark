#pragma once

#include "bench_config.h"
#include "sdkconfig.h"

#ifdef CONFIG_BT_ENABLED
void bench_bt_start(const bench_profile_t *profile);
void bench_bt_stop(void);
#else
static inline void bench_bt_start(const bench_profile_t *profile) { (void)profile; }
static inline void bench_bt_stop(void) {}
#endif
