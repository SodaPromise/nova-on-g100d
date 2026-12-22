/* Simulator only. Upstream uses a bounded row ring, independent of total width.
 * Lift the GX80 width guard for G100D 5184px stills without altering upstream. */
#define G9G_HOST
#include "g9grain.h"
#undef G9G_MAXW
#define G9G_MAXW 5184u
#include "g9grain.c"

#ifdef _WIN32
__declspec(dllexport) int v9_grain_y(u8 *y, u32 w, u32 h, int level, u32 seed)
{
    if (!y || !h || h > 5184u || !w || w > G9G_MAXW) return -1;
    int cls = w*h >= 12000000u ? 3 : w*h >= 6000000u ? 2 : 1;
    return g9g_band(y,y,w,h,w,level,cls,seed);
}

#endif
