/* Archipelia: Hyrule's time of day for the on-screen tracker's clock (ap_hudfeed.c, HOS_OPT_AP_HUD_TIME) */
#pragma once
/* Minutes since midnight, 0 to 1439 (floored), or -1 when the world is not up or the value makes no sense */
int ap_hudtime_minutes(void);
