/* Pure stock-font 4-bit RLE glyph cache (supports up to 38x38, pixel-exact to PC).
 * - cache16: 112 slots + 16,128 B RLE arena (~17.9 KiB total, ~85-130 glyphs hot in RAM).
 * - cache12:  48 slots +  7,800 B RLE arena (~8.5 KiB total).
 */

#if SLOTS >= 16
#define RLE_SLOTS 112
#define RLE_ARENA 16128
#else
#define RLE_SLOTS 48
#define RLE_ARENA 7800
#endif

typedef struct {
 u16 cp;
 u8  px, size;
 u16 off, len;
 signed char bx, by;
 u8  w, h, adv;
 u8  valid;
} rle_slot_t;

typedef struct {
 rle_slot_t slot[RLE_SLOTS];
 u8 arena[RLE_ARENA];
} rle_cache_t;

static rle_cache_t rcache __attribute__((section(".glyphcache"), aligned(4)));
static u16 r_pos, r_next;
static draw_glyph_fn prev_draw;

static void rcache_reset(void)
{
 for (int i = 0; i < RLE_SLOTS; i++) rcache.slot[i].valid = 0;
 r_pos = 0;
 r_next = 0;
}

static rle_slot_t *rcache_find(u16 cp, u8 px, u8 size)
{
 for (int i = 0; i < RLE_SLOTS; i++) {
  rle_slot_t *s = &rcache.slot[i];
  if (s->valid && s->cp == cp && s->px == px && s->size == size) return s;
 }
 return 0;
}

static rle_slot_t *rcache_alloc(u16 len, u8 **dst_out)
{
 if (len > RLE_ARENA) return 0;
 u16 pos = r_pos;
 if ((u32)pos + len > RLE_ARENA) pos = 0;
 u16 end = (u16)(pos + len);
 rle_slot_t *pick = 0;
 for (int i = 0; i < RLE_SLOTS; i++) {
  rle_slot_t *s = &rcache.slot[i];
  if (!s->valid) { if (!pick) pick = s; continue; }
  if (s->len && s->off < end && (u32)s->off + s->len > pos) {
   s->valid = 0;
   if (!pick) pick = s;
  }
 }
 if (!pick) {
  pick = &rcache.slot[r_next];
  if (++r_next >= RLE_SLOTS) r_next = 0;
 }
 pick->valid = 0;
 pick->off = pos;
 pick->len = len;
 r_pos = end;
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
 rle_slot_t *s = rcache_alloc((u16)rlen, &dst);
 if (!s) return 0;
 for (int i = 0; i < rlen; i++) dst[i] = tmp[i];
 s->cp = cp; s->px = style[0]; s->size = style[1];
 s->bx = (signed char)x0; s->by = (signed char)y0; s->w = (u8)gw; s->h = (u8)gh; s->adv = (u8)w;
 s->valid = 1;
 return s;
}

static void draw_rle_glyph(const rle_slot_t *s, int gx, int gy, u32 col, int left, int top, int right, int bottom)
{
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
   if (draw) {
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
