/* Archipelia: the Load list's memory trace, HOS_AP_LOAD_TRACE=1 (ap_loadtrace.c) */
#pragma once
#include <stdint.h>
void ap_loadtrace_tick(uint64_t screen);   /* each menu screen's update: the Load list's only, nothing when the variable is unset */
