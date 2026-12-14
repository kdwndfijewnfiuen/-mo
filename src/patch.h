#pragma once
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
bool ywp_patch_init(void);
bool ywp_apply_named(const char *name, bool enable);
const char *ywp_last_error(void);
#ifdef __cplusplus
}
#endif
