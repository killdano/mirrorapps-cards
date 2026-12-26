// Exercise the public renderer without a map, SDK or emulator. Only direct
// framebuffer writes matter here. Text and primitives are drawn by Pebble.
#include <assert.h>
#include <time.h>
#include "../meui_card.h"
#ifdef PBL_PLATFORM_GABBRO
enum { W = 260, H = 260 };
#else
enum { W = 200, H = 228 };
#endif
typedef int GContext;
typedef const char *GFont;
typedef struct { uint8_t data[H][W]; } GBitmap;
typedef struct { uint8_t *data; int min_x, max_x; } GBitmapDataRowInfo;
typedef struct { int w,h; } GSize;
static GBitmap screen;
static int captured;
static GBitmap *graphics_capture_frame_buffer(GContext *ctx) {
  assert(!captured);
  captured = 1;
  return &screen;
}
static void graphics_release_frame_buffer(GContext *ctx, GBitmap *fb) {
  assert(captured && fb == &screen);
  captured = 0;
}
static GBitmapDataRowInfo gbitmap_get_data_row_info(GBitmap *fb, uint16_t y) {
  assert(captured && y < H);
  int inset = 0;
#ifdef PBL_PLATFORM_GABBRO
  while ((130-inset)*(130-inset) + (130-y)*(130-y) > 130*130) ++inset;
#endif
  return (GBitmapDataRowInfo){fb->data[y],inset,W-1-inset};
}
#define GRect(x,y,w,h) ((GRect){{x,y},{w,h}})
#define gbitmap_get_bounds(fb) GRect(0,0,W,H)
#define GColorBlack ((GColor){0xc0})
#define GColorWhite ((GColor){0xff})
#define GColorLightGray ((GColor){0xea})
#define GColorDarkGray ((GColor){0xd5})
#define GColorRed ((GColor){0xf0})
#define GColorCyan ((GColor){0xcf})
#define GColorBlueMoon ((GColor){0xc7})
#define GColorBabyBlueEyes ((GColor){0xdb})
#define GColorVividVioletARGB8 0xe3
#define GColorVividViolet ((GColor){GColorVividVioletARGB8})
#define FONT_KEY_GOTHIC_14 "14"
#define FONT_KEY_GOTHIC_14_BOLD "14"
#define FONT_KEY_GOTHIC_18 "18"
#define FONT_KEY_GOTHIC_18_BOLD "18"
#define FONT_KEY_GOTHIC_24 "24"
#define FONT_KEY_GOTHIC_24_BOLD "24"
#define FONT_KEY_GOTHIC_28_BOLD "28"
#define FONT_KEY_BITHAM_30_BLACK "30"
#define FONT_KEY_BITHAM_42_BOLD "42"
#define fonts_get_system_font(k) (k)
#define graphics_text_layout_get_content_size(s,f,...) ((GSize){(int)strlen(s)*7,atoi(f)})
#define time_ms(s,m) (*(s)=0,*(m)=0)
#define graphics_context_set_antialiased(...) ((void)0)
#define graphics_context_set_fill_color(...) ((void)0)
#define graphics_context_set_stroke_color(...) ((void)0)
#define graphics_context_set_stroke_width(...) ((void)0)
#define graphics_context_set_text_color(...) ((void)0)
#define graphics_draw_text(...) ((void)0)
#define graphics_draw_line(...) ((void)0)
#define graphics_draw_arc(...) ((void)0)
#define graphics_draw_circle(...) ((void)0)
#define graphics_fill_circle(...) ((void)0)
#define graphics_fill_rect(...) ((void)0)
#define MM_OVERLAY 1
#include "../meui_card.c"

static void check(bool night, bool music) {
  MeuiCardStyle st = { .bg = night ? GColorBlack : GColorWhite,
                       .rule = {night ? 0xda : 0xc5} };
  MeuiCard c = {.phase=MEUI_CARD_UP, .count=1, .kind=music ? MEUI_CARD_KIND_MUSIC : MEUI_CARD_KIND_MESSAGE};
  strcpy(c.text, "Hello");
  meui_card_fit(&c, W);
  int height = c.h, edge = H-height;
  memset(&screen, st.bg.argb, sizeof(screen));
  meui_card_draw(NULL, &c, &st, 0, W, H);
  int prev = W;
  for (int r=0; r<=MEUI_CARD_SHADOW; ++r) {
    int n = 0;
    for (int x=W/4; x<3*W/4; ++x) n += screen.data[edge-1-r][x]==st.rule.argb;
    assert(n < prev);
    if (!r) assert(n == W/2);
    if (r==MEUI_CARD_SHADOW) assert(n == 0);
    prev = n;
  }
  assert(!meui_card_hit(&c,edge-1,H) && meui_card_hit(&c,edge,H));
  assert(meui_card_cover_px(&c,W)==height);
  // A host can also rely on the default contrast or pick its own ink.
  st.rule.argb=0;
  meui_card_draw(NULL,&c,&st,0,W,H);
  assert(screen.data[edge-1][W/2]==(night ? 0xda : 0xc5));
  st.rule.argb=0xd5;
  // The shadow follows both corners and the back of the stack during a swipe.
  c.count=3;
  c.dx=17;
  c.dy=6;
  memset(&screen, st.bg.argb, sizeof(screen));
  meui_card_draw_inset(NULL,&c,&st,0,W,H,30);
  assert(screen.data[edge+6-2*MEUI_CARD_EDGE-1][W/2]==st.rule.argb);
  assert(screen.data[edge+6-1][W/2]==st.rule.argb);
  assert(screen.data[edge+6-1][c.dx]==st.bg.argb);
  assert(c.h==height && !captured);
  // Clip the animation to the last framebuffer row and the round bezel.
  memset(&screen, 0, sizeof(screen));
  for (c.dy=c.h-1;c.dy<=c.h+MEUI_CARD_SHADOW;++c.dy)
    meui_card_draw(NULL,&c,&st,0,W,H);
  assert(!captured);
#ifdef PBL_PLATFORM_GABBRO
  assert(!screen.data[H-1][30]);
#endif
}
int main(void) {
  for (int night=0;night<2;night++) {
#ifndef MEUI_CARD_PLAYER_ONLY
    check(night,false);
#endif
#ifndef MEUI_CARD_MESSAGE_ONLY
    check(night,true);
#endif
  }
}
