/* Pure stock-font 4-bit RLE glyph cache (supports up to 38x38, pixel-exact to PC).
 * Plan 1 upgrades:
 *   - standard (SLOTS>=32): 448 slots + 61,440 B RLE arena (~69.8 KiB, holds entire Classic NOVA CJK set)
 *   - cache16  (SLOTS>=16): 240 slots + 33,792 B RLE arena (~38.4 KiB, holds Home + Shelf + Settings + LUT)
 *   - cache12  (SLOTS< 16):  48 slots +  7,800 B RLE arena (~8.9 KiB)
 *   - O(1) 128-bucket hash lookup + true LRU slot eviction + arena hot-glyph skip (eliminates FIFO thrashing!)
 *   - Plan 2 pre-warm support: skips pixel blending in draw_rle_glyph() when g_prewarm_only != 0.
 */

#if SLOTS >= 32
#define RLE_SLOTS 448
#define RLE_ARENA 61440
#elif SLOTS >= 16
#define RLE_SLOTS 208
#define RLE_ARENA 28672
#else
#define RLE_SLOTS 48
#define RLE_ARENA 7800
#endif

#define RLE_HBUCKETS 128
#define RLE_HNONE    0xFFFFu

extern int g_prewarm_only;

typedef struct {
 u16 cp;
 u8  px, size;
 u16 off, len;
 u16 used;
 u16 hnext;
 signed char bx, by;
 u8  w, h, adv;
 u8  valid;
} rle_slot_t;

typedef struct {
 u16 hhead[RLE_HBUCKETS];
 rle_slot_t slot[RLE_SLOTS];
 u8 arena[RLE_ARENA];
} rle_cache_t;

static rle_cache_t rcache __attribute__((section(".glyphcache"), aligned(4)));
static u16 r_pos, r_clock;
static draw_glyph_fn prev_draw;

static inline u32 rcache_hash(u16 cp, u8 px, u8 size)
{
 return (u32)((cp * 257u) ^ ((u32)px * 31u) ^ ((u32)size * 7u)) & (RLE_HBUCKETS - 1u);
}

static inline u16 rcache_tick(void)
{
 if (++r_clock == 0u) {
  for (int i = 0; i < RLE_SLOTS; i++) {
   if (rcache.slot[i].valid) rcache.slot[i].used >>= 1;
  }
  r_clock = 0x8000u;
 }
 return r_clock;
}

static void rcache_reset(void)
{
 for (int i = 0; i < RLE_HBUCKETS; i++) rcache.hhead[i] = RLE_HNONE;
 for (int i = 0; i < RLE_SLOTS; i++) {
  rcache.slot[i].valid = 0;
  rcache.slot[i].hnext = RLE_HNONE;
 }
 r_pos = 0;
 r_clock = 0;
}

static void rcache_unlink(int idx)
{
 rle_slot_t *s = &rcache.slot[idx];
 if (!s->valid) return;
 u32 b = rcache_hash(s->cp, s->px, s->size);
 u16 *pp = &rcache.hhead[b];
 while (*pp != RLE_HNONE) {
  if (*pp == (u16)idx) {
   *pp = s->hnext;
   break;
  }
  pp = &rcache.slot[*pp].hnext;
 }
 s->valid = 0;
 s->hnext = RLE_HNONE;
}

static rle_slot_t *rcache_find(u16 cp, u8 px, u8 size)
{
 u32 b = rcache_hash(cp, px, size);
 for (u16 i = rcache.hhead[b]; i != RLE_HNONE; i = rcache.slot[i].hnext) {
  rle_slot_t *s = &rcache.slot[i];
  if (s->cp == cp && s->px == px && s->size == size) {
   s->used = rcache_tick();
   return s;
  }
 }
 return 0;
}

static int rcache_alloc(u16 len, u8 **dst_out)
{
 if (len > RLE_ARENA) return -1;
 u32 pos = r_pos;
 /* Skip over recently-used glyphs in the arena ring to prevent thrashing the active screen */
 for (int tries = 0; tries < 4; tries++) {
  if (pos + len > RLE_ARENA) pos = 0;
  u32 end = pos + len;
  u32 skip_to = 0;
  for (int i = 0; i < RLE_SLOTS; i++) {
   rle_slot_t *s = &rcache.slot[i];
   if (s->valid && s->len && s->off < end && (u32)s->off + s->len > pos) {
    if ((u32)(r_clock - s->used) < 128u) {
     u32 nxt = (u32)s->off + s->len;
     if (nxt > skip_to) skip_to = nxt;
    }
   }
  }
  if (!skip_to) break;
  pos = skip_to;
 }
 if (pos + len > RLE_ARENA) pos = 0;
 u32 end = pos + len;
 int pick = -1;
 for (int i = 0; i < RLE_SLOTS; i++) {
  rle_slot_t *s = &rcache.slot[i];
  if (!s->valid) {
   if (pick < 0) pick = i;
   continue;
  }
  if (s->len && s->off < end && (u32)s->off + s->len > pos) {
   rcache_unlink(i);
   if (pick < 0) pick = i;
  }
 }
 if (pick < 0) {
  /* All slots valid: evict the true least-recently-used slot */
  u32 oldest_age = 0;
  pick = 0;
  for (int i = 0; i < RLE_SLOTS; i++) {
   u32 age = (u32)(r_clock - rcache.slot[i].used);
   if (age >= oldest_age) {
    oldest_age = age;
    pick = i;
   }
  }
  rcache_unlink(pick);
 }
 rle_slot_t *s = &rcache.slot[pick];
 s->off = (u16)pos;
 s->len = len;
 r_pos = (u16)end;
 if (dst_out) *dst_out = &rcache.arena[pos];
 return pick;
}

extern int gd_font_call(const u8*,const u16*,u8*,int,int);
static rle_slot_t *gd_load_rle(u8 *style, u16 cp)
{
 if (!gd_font_service) return 0;
 u16 text[2] = { cp, 0 };
 for (int i = 0; i < 1600; i++) gbuf[i] = 0;
 if (gd_font_call(style, text, gbuf, 40, 40)) return 0;
 int x0 = 40, y0 = 40, x1 = -1, y1 = -1, maxx = 0;
 for (int r = 0; r < 40; r++) {
  const u8 *row = gbuf + r * 40;
  for (int c = 0; c < 40; c++) {
   if (row[c]) {
    if (c < x0) x0 = c;
    if (c > x1) x1 = c;
    if (r < y0) y0 = r;
    if (r > y1) y1 = r;
    if (c + 1 > maxx) maxx = c + 1;
   }
  }
 }
 int w = maxx;
 if (cp >= 0x3000 && cp < 0xa000) w = style[0];
 else if (cp >= 0xff01 && cp <= 0xff60) w = style[0];
 else w += 2;
 if (!w) w = style[0];
 u8 tmp[1024];
 int rlen = 0, gw = 0, gh = 0;
 if (x1 >= x0 && y1 >= y0) {
  gw = x1 - x0 + 1; gh = y1 - y0 + 1;
  int total = gw * gh, i = 0;
  while (i < total && rlen < (int)sizeof(tmp)) {
   int ry = i / gw, rx = i - ry * gw;
   u8 v = gbuf[(y0 + ry) * 40 + (x0 + rx)] & 15u;
   int run = 1;
   if (v == 0) {
    while (i + run < total && run < 128) {
     int ny = (i + run) / gw, nx = (i + run) - ny * gw;
     if (gbuf[(y0 + ny) * 40 + (x0 + nx)] & 15u) break;
     run++;
    }
    tmp[rlen++] = (u8)(0x80u | (u32)(run - 1));
   } else {
    while (i + run < total && run < 8) {
     int ny = (i + run) / gw, nx = (i + run) - ny * gw;
     if ((gbuf[(y0 + ny) * 40 + (x0 + nx)] & 15u) != v) break;
     run++;
    }
    tmp[rlen++] = (u8)(((u32)(run - 1) << 4) | v);
   }
   i += run;
  }
 } else { x0 = 0; y0 = 0; }
 u8 *dst = 0;
 int idx = rcache_alloc((u16)rlen, &dst);
 if (idx < 0) return 0;
 rle_slot_t *s = &rcache.slot[idx];
 for (int i = 0; i < rlen; i++) dst[i] = tmp[i];
 s->cp = cp; s->px = style[0]; s->size = style[1];
 s->bx = (signed char)x0; s->by = (signed char)y0; s->w = (u8)gw; s->h = (u8)gh; s->adv = (u8)w;
 s->used = rcache_tick();
 u32 b = rcache_hash(cp, style[0], style[1]);
 s->hnext = rcache.hhead[b];
 rcache.hhead[b] = (u16)idx;
 s->valid = 1;
 return s;
}

static void draw_rle_glyph(const rle_slot_t *s, int gx, int gy, u32 col, int left, int top, int right, int bottom)
{
 if (g_prewarm_only) return;
 int gw = s->w, gh = s->h, rlen = s->len;
 if (!gw || !gh || !rlen) return;
 if (gy + gh <= top || gy >= bottom || gx + gw <= left || gx >= right) return;
 const u8 *rle = &rcache.arena[s->off];
 int rx = 0, ry = 0;
 for (int p = 0; p < rlen && ry < gh; p++) {
  u8 t = rle[p];
  if (t & 0x80u) {
   rx += (int)(t & 0x7Fu) + 1;
   while (rx >= gw) { rx -= gw; ry++; }
  } else {
   int run = (int)(t >> 4) + 1;
   u32 a = (u32)(t & 15u) * 17u;
   while (run-- && ry < gh) {
    int py = gy + ry, px = gx + rx;
    if (py >= top && py < bottom && px >= left && px < right) {
     u32 *row = g_row(py);
     row[px] = g_mix(row[px], col, a);
    }
    if (++rx >= gw) { rx = 0; ry++; }
   }
  }
 }
}

static int arm_txt_cached(int x, int y, const char *s, u32 c, int size, int ratio, int draw)
{
 int left, top, right, bottom, pen = x;
 g_getclip(&left, &top, &right, &bottom);
 if (size > 38) size = 38;
 if (draw && (y >= bottom || y + size + 4 <= top)) return 0;
 if (prev_draw != gd_font_service) { rcache_reset(); prev_draw = gd_font_service; }
 int px = (size * ratio + 128) >> 8;
 if (px > 38) px = 38;
 if (px < 6) px = 6;
 u8 style[12] = { (u8)px, (u8)size };
 while (*s) {
  unsigned cp = next_cp(&s);
  if (cp == 32u) { pen += px / 3; continue; }
  if ((!draw || y >= bottom || y + 40 <= top) &&
      ((cp >= 0x3000u && cp < 0xa000u) || (cp >= 0xff01u && cp <= 0xff60u))) {
   pen += px;
   continue;
  }
  rle_slot_t *g = 0;
  if (cp <= 0xFFFFu && gd_font_service) {
   g = rcache_find((u16)cp, style[0], style[1]);
   if (!g) g = gd_load_rle(style, (u16)cp);
  }
  if (g) {
   if (draw && !g_prewarm_only) {
    int rlim = pen + g->adv;
    if (rlim > right) rlim = right;
    draw_rle_glyph(g, pen + g->bx, y + g->by, c, left, top, rlim, bottom);
   }
   pen += g->adv;
  } else {
   pen += px;
  }
 }
 return pen - x;
}
