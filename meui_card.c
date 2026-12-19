// MirrorApps Cards for Pebble. Rendering, animation and gestures.
// Copyright (c) 2026 Dan McCarthy. All rights reserved.
// Include once in an overlay after meui_card.h. The host owns all state.
#ifndef MM_OVERLAY
#error "Build the card in an overlay"
#endif
#ifndef MEUI_FN
#define MEUI_FN static __attribute__((unused))
#endif

// Combine whole seconds and the millisecond fraction. Use unsigned
// differences for elapsed time across the 32-bit wraparound.
MEUI_FN uint32_t meui_now_ms(void) {
  time_t sec; uint16_t ms;
  time_ms(&sec, &ms);
  return (uint32_t)sec * 1000u + ms;
}

// Cubic ease-out in fixed point. A value of 1024 means the motion is complete.
MEUI_FN int32_t meui_ease_out3(uint32_t t, uint32_t dur) {
  if (dur == 0 || t >= dur) return 1024;
  int32_t u = (int32_t)(((dur - t) << 10) / dur);   // 1024..1
  return 1024 - ((((u * u) >> 10) * u) >> 10);
}

// Play / stop / pause glyph of size s centred on (cx, cy).
MEUI_FN void meui_vcr_glyph(GContext *ctx, int kind, int cx, int cy, int s, GColor c) {
  graphics_context_set_fill_color(ctx, c);
  graphics_context_set_stroke_color(ctx, c);
  graphics_context_set_stroke_width(ctx, 1);
  int r = s / 2;
  if (kind == MEUI_VCR_PLAY) {        // triangle from a stack of lines
    for (int dy = -r; dy <= r; dy++) {
      int w = r - (dy < 0 ? -dy : dy);
      graphics_draw_line(ctx, GPoint(cx - r / 2, cy + dy), GPoint(cx - r / 2 + w, cy + dy));
    }
  } else if (kind == MEUI_VCR_STOP) { // square
    graphics_fill_rect(ctx, GRect(cx - r + 1, cy - r + 1, s - 2, s - 2), 0, GCornerNone);
  } else {                            // pause: two bars
    int bw = r / 2;
    graphics_fill_rect(ctx, GRect(cx - r, cy - r, bw, s), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(cx + r - bw, cy - r, bw, s), 0, GCornerNone);
  }
}

// ----------------------------------------------------------------------------
// Message cards
// ----------------------------------------------------------------------------

// Quadratic ease-in accelerates the card during dismissal.
MEUI_FN int32_t meui_ease_in2(uint32_t t, uint32_t dur) {
  if (dur == 0 || t >= dur) return 1024;
  int32_t u = (int32_t)((t << 10) / dur);
  return (u * u) >> 10;
}

// Use Vivid Violet when the host supplies no badge colour.
MEUI_FN GColor meui_card_net(const MeuiCard *c) {
  GColor g;
  g.argb = c->color ? c->color : GColorVividVioletARGB8;
  return g;
}

// A clear background selects the default white card.
MEUI_FN GColor meui_card_bg(const MeuiCardStyle *st) {
  return (st->bg.argb & 0xC0) ? st->bg : GColorWhite;
}

// Choose the higher-contrast text colour for any GColor8 background.
// The table converts each two-bit sRGB channel to linear light in
// thousandths. Black and white give equal contrast near luminance 0.179,
// where (L + 0.05)^2 = 1.05 * 0.05.
MEUI_FN GColor meui_card_ink(GColor band) {
  static const uint16_t lin[4] = { 0, 91, 402, 1000 };   // per mille
  uint8_t a = band.argb;
  int32_t lum = 2126 * (int32_t)lin[(a >> 4) & 3] + 7152 * (int32_t)lin[(a >> 2) & 3] +
                722 * (int32_t)lin[a & 3];                // per mille x 10000
  return lum > 1791300 ? GColorBlack : GColorWhite;
}

// An explicit text colour overrides the automatic contrast choice.
MEUI_FN GColor meui_card_fg(const MeuiCardStyle *st, GColor band) {
  return (st->ink.argb & 0xC0) ? st->ink : meui_card_ink(band);
}

// Outline badges below 2:1 contrast with the card. The table stores
// relative luminance in thousandths for each of the 64 RGB values after
// Pebble screenshot colour correction. The correction matters near the
// threshold, where nominal RGB can overstate the contrast on Time 2.
MEUI_FN bool meui_card_ring(GColor badge, GColor band) {
  static const uint16_t lum[64] = {
       0,   13,   58,  142,   56,   69,  110,  191,
     257,  269,  315,  393,  627,  648,  686,  766,
      21,   33,   76,  155,   77,   89,  134,  211,
     278,  292,  335,  413,  654,  669,  709,  787,
      97,  109,  152,  230,  152,  165,  208,  285,
     355,  368,  407,  488,  726,  741,  786,  861,
     236,  244,  290,  369,  290,  303,  343,  425,
     492,  507,  549,  629,  853,  875,  919, 1000,
  };
  int32_t a = lum[badge.argb & 0x3F], b = lum[band.argb & 0x3F];
  int32_t hi = a > b ? a : b, lo = a > b ? b : a;
  return hi + 50 < 2 * (lo + 50);
}

// Draw a speech bubble at (bx, by) on the service colour. The optional
// one-pixel outline uses the card text colour.
MEUI_FN void meui_card_badge(GContext *ctx, GColor net, GColor band, GColor ink,
                             int bx, int by) {
  const int s = MEUI_CARD_BADGE, r = MEUI_CARD_BADGE_R;
  int in = 0;
  if (meui_card_ring(net, band)) {
    graphics_context_set_fill_color(ctx, ink);
    graphics_fill_rect(ctx, GRect(bx, by, s, s), r, GCornersAll);
    in = 1;
  }
  graphics_context_set_fill_color(ctx, net);
  graphics_fill_rect(ctx, GRect(bx + in, by + in, s - 2 * in, s - 2 * in), r - in, GCornersAll);
  // The bubble: a rounded body, 12 x 9, and its tail out of the lower left,
  // three steps down to a point.
  graphics_context_set_fill_color(ctx, meui_card_ink(net));
  graphics_fill_rect(ctx, GRect(bx + 3, by + 3, 12, 9), 4, GCornersAll);
  graphics_fill_rect(ctx, GRect(bx + 4, by + 11, 4, 1), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bx + 4, by + 12, 3, 1), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bx + 4, by + 13, 2, 1), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(bx + 4, by + 14, 1, 1), 0, GCornerNone);
}

// The width the sender and the message get: the whole card, less margins.
MEUI_FN int meui_card_text_w(int w) {
  return w - 2 * MEUI_CARD_MARGIN;
}

// Return zero for an absent or unsupported photo.
MEUI_FN int meui_card_photo_d(const MeuiCard *c) {
  int d = c->photo ? c->photo_d : 0;
  return d >= MEUI_CARD_PHOTO_MIN && d <= MEUI_CARD_PHOTO_D ? d : 0;
}

// Try fonts from largest to smallest. Bitham lacks accented characters,
// so only ASCII text uses it. The vertical offsets align the glyphs.
#define MEUI_CARD_FONTS   4
#define MEUI_CARD_TEXT_Y  23   // the message's first line, below the card's top
#define MEUI_CARD_FOOT    6    // under its last line
static const char *const MEUI_CARD_FONT[MEUI_CARD_FONTS] = {
  FONT_KEY_BITHAM_42_BOLD, FONT_KEY_BITHAM_30_BLACK, FONT_KEY_GOTHIC_28_BOLD, FONT_KEY_GOTHIC_24_BOLD };
static const uint8_t MEUI_CARD_FONT_LINES[MEUI_CARD_FONTS] = { 1, 1, 2, 3 };
static const uint8_t MEUI_CARD_FONT_UP[MEUI_CARD_FONTS] = { 8, 4, 0, 0 };

MEUI_FN GFont meui_card_font(int i) {
  return fonts_get_system_font(MEUI_CARD_FONT[i >= 0 && i < MEUI_CARD_FONTS ? i : MEUI_CARD_FONTS - 1]);
}
MEUI_FN int meui_card_text_h(const char *s, GFont f, int lw) {
  return graphics_text_layout_get_content_size(s, f, GRect(0, 0, lw, 600),
      GTextOverflowModeWordWrap, GTextAlignmentLeft).h;
}
// A line's height in f.
MEUI_FN int meui_card_lh(GFont f) {
  int h = meui_card_text_h("Ag", f, 200);
  return h > 0 ? h : 1;
}
// How many lines s takes in f at width lw (at least 1).
MEUI_FN int meui_card_lines(const char *s, GFont f, int lw) {
  int lh = meui_card_lh(f), n = (meui_card_text_h(s, f, lw) + lh / 2) / lh;
  return n > 0 ? n : 1;
}
// s in f at width lw takes one line.
MEUI_FN bool meui_card_one_line(const char *s, GFont f, int lw) {
  return meui_card_lines(s, f, lw) <= 1;
}

// The first n bytes of s into buf (MEUI_CARD_TEXT_LEN), NUL-terminated.
// No libc in the kit.
MEUI_FN void meui_card_head(char *buf, const char *s, int n) {
  if (n > MEUI_CARD_TEXT_LEN - 1) n = MEUI_CARD_TEXT_LEN - 1;
  for (int i = 0; i < n; i++) buf[i] = s[i];
  buf[n] = 0;
}

// Past the spaces and line breaks at s.
MEUI_FN const char *meui_card_skip(const char *s) {
  while (*s == ' ' || *s == '\n') s++;
  return s;
}

// Return the first line length in bytes. Wrap at a word boundary or an
// explicit newline. If the first word overflows, break between UTF-8
// characters so the second line starts with a complete character.
MEUI_FN int meui_card_line1(const char *s, GFont f, int lw) {
  char buf[MEUI_CARD_TEXT_LEN];
  int fit = 0;
  for (int i = 0; i < MEUI_CARD_TEXT_LEN; i++) {
    char ch = i < MEUI_CARD_TEXT_LEN - 1 ? s[i] : 0;
    if (ch != ' ' && ch != '\n' && ch != 0) continue;
    if (i > 0 && s[i - 1] != ' ' && s[i - 1] != '\n') {   // a word ends here
      meui_card_head(buf, s, i);
      if (!meui_card_one_line(buf, f, lw)) break;
      fit = i;
    }
    if (ch != ' ') return fit ? fit : i;   // a line break, or the end
  }
  if (fit) return fit;
  int i = 0;   // one word wider than the line
  while (i < MEUI_CARD_TEXT_LEN - 1 && s[i]) {
    int j = i + 1;
    while (j < MEUI_CARD_TEXT_LEN - 1 && ((uint8_t)s[j] & 0xC0) == 0x80) j++;
    meui_card_head(buf, s, j);
    if (i && !meui_card_one_line(buf, f, lw)) break;
    i = j;
  }
  return i;
}

// Measure the card at width w. Only the first line shares space with
// the photo. If no font fits, cap the line count and let the renderer
// add an ellipsis.
MEUI_FN void meui_card_fit(MeuiCard *c, int w) {
  if (c->kind == MEUI_CARD_KIND_MUSIC) {   // Music layout depends on the controls and expansion state.
    c->brk = 0;
    c->font = MEUI_CARD_FONTS - 1;
    c->h = (int16_t)(c->music & MEUI_MUSIC_OPEN ? meui_card_music_open_h(c) : MEUI_CARD_MUSIC_H);
    return;
  }
  bool plain = true, d = meui_card_photo_d(c) != 0;
  for (const char *q = c->text; *q; q++) if ((uint8_t)*q >= 0x80) { plain = false; break; }
  int tw = meui_card_text_w(w), nw = w - MEUI_CARD_PHOTO_TX - MEUI_CARD_MARGIN;
  int i = plain ? 0 : 2, lines = 1, brk = 0;
  for (; i < MEUI_CARD_FONTS; i++) {
    GFont f = meui_card_font(i);
    if (d) {
      brk = meui_card_line1(c->text, f, nw);
      const char *rest = meui_card_skip(c->text + brk);
      lines = 1 + (*rest ? meui_card_lines(rest, f, tw) : 0);
    } else {
      lines = meui_card_lines(c->text, f, tw);
    }
    if (lines <= MEUI_CARD_FONT_LINES[i]) break;
  }
  if (i >= MEUI_CARD_FONTS) { i = MEUI_CARD_FONTS - 1; lines = MEUI_CARD_FONT_LINES[i]; }
  c->font = (uint8_t)i;
  c->brk = (uint8_t)(d ? brk : 0);
  int h = MEUI_CARD_TEXT_Y + lines * meui_card_lh(meui_card_font(i)) + MEUI_CARD_FOOT;
  if (d && h < MEUI_CARD_H) h = MEUI_CARD_H;
  c->h = (int16_t)h;
}

// Animate dismissal from the current position. The host can inspect
// c->why when meui_card_step() reports MEUI_CARD_EV_GONE.
MEUI_FN void meui_card_leave(MeuiCard *c, int dir, int why, uint32_t now) {
  if (c->phase == MEUI_CARD_HIDDEN) return;
  c->phase = MEUI_CARD_OUT;
  c->dir = (uint8_t)dir;
  c->why = (uint8_t)why;
  c->fx = c->dx;
  c->fy = c->dy;
  c->t0 = now;
}

// Measure the host-supplied content. A new card enters after c->wait ms.
// Replacing visible content increments the stack count without restarting
// the entrance animation. Call meui_card_step() after either change.
MEUI_FN void meui_card_put(MeuiCard *c, int w, uint32_t now) {
  bool up = c->phase != MEUI_CARD_HIDDEN && c->phase != MEUI_CARD_OUT;
  uint32_t wait = up ? 0 : c->wait;
  c->wait = 0;
  meui_card_fit(c, w);
  if (!up) {
    c->count = 1;
    c->phase = MEUI_CARD_IN;
    c->t0 = now + wait;
    c->dx = 0;
    c->dy = (int16_t)(c->h + MEUI_CARD_SHADOW);   // below the screen, shadow and all
    c->axis = 0;
    c->why = MEUI_CARD_EV_NONE;
  } else if (c->count < 99) {
    c->count++;
  }
  c->until = now + wait + MEUI_CARD_SHOW_MS;
}

// Advance the animation and return the delay in milliseconds until the
// next step. Zero stops the timer. Redraw after every step, including
// the one that reports MEUI_CARD_EV_GONE.
MEUI_FN uint32_t meui_card_step(MeuiCard *c, uint32_t now, int w, int *ev) {
  *ev = MEUI_CARD_EV_NONE;
  uint32_t t = now - c->t0;
  if (c->phase == MEUI_CARD_IN) {
    // Waiting below the screen while the app's bottom bar slides away.
    int32_t early = (int32_t)(c->t0 - now);
    if (early > 0) {
      c->dx = 0;
      c->dy = (int16_t)(c->h + MEUI_CARD_SHADOW);
      return (uint32_t)early;
    }
    // Vertical offsets in thousandths of the combined card and shadow height.
    // Negative values create a short overshoot before the card settles.
    static const int16_t in[MEUI_CARD_IN_FRAMES] = { 1000, 983, 661, -68, -34, -17, 0 };
    uint32_t k = t / MEUI_CARD_FRAME_MS;
    if (k < MEUI_CARD_IN_FRAMES) {
      c->dx = 0;
      int32_t v = (int32_t)in[k] * (c->h + MEUI_CARD_SHADOW);
      c->dy = (int16_t)((v + (v < 0 ? -500 : 500)) / 1000);   // rounded
      return MEUI_CARD_FRAME_MS - (t % MEUI_CARD_FRAME_MS);
    }
    c->phase = MEUI_CARD_UP;
    c->dx = 0;
    c->dy = 0;
  }
  if (c->phase == MEUI_CARD_BACK) {
    if (t < MEUI_CARD_BACK_MS) {
      int32_t f = 1024 - meui_ease_out3(t, MEUI_CARD_BACK_MS);
      c->dx = (int16_t)(c->fx * f / 1024);
      c->dy = (int16_t)(c->fy * f / 1024);
      return MEUI_CARD_FRAME_MS;
    }
    c->phase = MEUI_CARD_UP;
    c->dx = 0;
    c->dy = 0;
    // Restart the shake delay after touch. For timed music cards, preserve
    // a later deadline set by the host.
    if (c->kind != MEUI_CARD_KIND_MUSIC || (c->music & MEUI_MUSIC_STAY)) {
      c->until = now + MEUI_CARD_SHOW_MS;
    } else {
      uint32_t u = now + (c->music & MEUI_MUSIC_NOTHING ? MEUI_CARD_MUSIC_IDLE_MS :
                          c->music & MEUI_MUSIC_OPEN ? MEUI_CARD_MUSIC_OPEN_MS : MEUI_CARD_MUSIC_POP_MS);
      if ((int32_t)(u - c->until) > 0) c->until = u;
    }
  }
  if (c->phase == MEUI_CARD_UP) {
    // Messages and pinned music cards wait for explicit dismissal.
    if (c->kind != MEUI_CARD_KIND_MUSIC || (c->music & MEUI_MUSIC_STAY)) return 0;
    int32_t left = (int32_t)(c->until - now);
    if (left > 0) return (uint32_t)left;
    meui_card_leave(c, MEUI_CARD_DOWN, MEUI_CARD_EV_TIMEOUT, now);
    t = 0;
  }
  if (c->phase == MEUI_CARD_OUT) {
    int tx = 0, ty = c->fy;
    if (c->dir == MEUI_CARD_LEFT)       tx = -w;
    else if (c->dir == MEUI_CARD_RIGHT) tx = w;
    else ty = c->h + MEUI_CARD_EDGES * MEUI_CARD_EDGE + MEUI_CARD_SHADOW;
    if (t < MEUI_CARD_OUT_MS) {
      int32_t f = meui_ease_in2(t, MEUI_CARD_OUT_MS);
      c->dx = (int16_t)(c->fx + (int32_t)(tx - c->fx) * f / 1024);
      c->dy = (int16_t)(c->fy + (int32_t)(ty - c->fy) * f / 1024);
      return MEUI_CARD_FRAME_MS;
    }
    c->phase = MEUI_CARD_HIDDEN;
    c->dx = 0;
    c->dy = 0;
    *ev = MEUI_CARD_EV_GONE;
    return 0;
  }
  return 0;   // HIDDEN, or DRAG (the finger moves it)
}

// After meui_card_hit() accepts a touch, keep the entire gesture here.
// The first movement past the drag threshold locks the axis. On release,
// handle the returned event and restart meui_card_step(). Redraw after
// each touch, including when the card follows the finger.
MEUI_FN int meui_card_touch(MeuiCard *c, int type, int x, int y, uint32_t now, int w) {
  if (type == MEUI_CARD_TOUCH_DOWN) {
    if (c->phase == MEUI_CARD_HIDDEN || c->phase == MEUI_CARD_OUT) return MEUI_CARD_EV_NONE;
    c->phase = MEUI_CARD_DRAG;
    c->axis = 0;
    c->fx = c->dx;
    c->fy = c->dy;
    c->tx0 = (int16_t)x;
    c->ty0 = (int16_t)y;
    c->t0 = now;
    return MEUI_CARD_EV_NONE;
  }
  if (c->phase != MEUI_CARD_DRAG) return MEUI_CARD_EV_NONE;
  int mx = x - c->tx0, my = y - c->ty0;
  int ax = mx < 0 ? -mx : mx, ay = my < 0 ? -my : my;
  if (c->axis == 0 && (ax >= MEUI_CARD_DRAG_PX || ay >= MEUI_CARD_DRAG_PX)) {
    c->axis = (uint8_t)(ax > ay ? 1 : 2);
  }
  if (c->axis == 1) {
    c->dx = (int16_t)(c->fx + mx);
    c->dy = c->fy;
  } else if (c->axis == 2) {
    int v = c->fy + my;
    c->dx = c->fx;
    c->dy = (int16_t)(v < 0 ? 0 : v);   // it never lifts off the bottom edge
  }
  if (type != MEUI_CARD_TOUCH_UP) return MEUI_CARD_EV_NONE;
  uint32_t dur = now - c->t0;
  bool quick = dur <= MEUI_CARD_SWIPE_MAX_MS;
  if (c->axis == 0) {
    if (dur <= MEUI_MT_TAP_MAX_MS && c->kind == MEUI_CARD_KIND_MUSIC) {
      c->phase = MEUI_CARD_BACK;   // Keep music controls available after a tap.
      c->fx = c->dx;
      c->fy = c->dy;
      c->t0 = now;
      return MEUI_CARD_EV_TAP;
    }
    if (dur <= MEUI_MT_TAP_MAX_MS) {
      meui_card_leave(c, MEUI_CARD_DOWN, MEUI_CARD_EV_OPEN, now);
      return MEUI_CARD_EV_OPEN;
    }
  } else if (c->axis == 1) {
    if ((quick && ax >= MEUI_CARD_SWIPE_MIN_PX) || ax * 3 >= w) {
      // Horizontal swipes on the single row switch control sets, except
      // when a swipe right can show an older message.
      int set = 0;
      if (c->kind == MEUI_CARD_KIND_MUSIC && (c->music & MEUI_MUSIC_ROW) &&
          !(mx > 0 && (c->page & MEUI_CARD_PAGE_OLDER))) {
        set = mx < 0 ? MEUI_CARD_EV_SET_NEXT : MEUI_CARD_EV_SET_PREV;
      } else if (c->page & MEUI_CARD_PAGE_ON) {
        // The host replaces the content and calls meui_card_fit() on a
        // page change. At either end of the list, the current card returns
        // to its resting position.
        int way = mx > 0 ? MEUI_CARD_PAGE_OLDER : MEUI_CARD_PAGE_NEWER;
        if (c->page & way) {
          c->phase = MEUI_CARD_BACK;
          c->fx = (int16_t)(mx > 0 ? -w / 2 : w / 2);
          c->fy = 0;
          c->dx = c->fx;
          c->dy = 0;
          c->t0 = now;
          return way == MEUI_CARD_PAGE_OLDER ? MEUI_CARD_EV_OLDER : MEUI_CARD_EV_NEWER;
        }
      } else {
        meui_card_leave(c, mx < 0 ? MEUI_CARD_LEFT : MEUI_CARD_RIGHT, MEUI_CARD_EV_DISMISS, now);
        return MEUI_CARD_EV_DISMISS;
      }
      if (set) {
        c->phase = MEUI_CARD_BACK;
        c->fx = c->dx;
        c->fy = c->dy;
        c->t0 = now;
        return set;
      }
    }
  } else if (my > 0 && ((quick && my >= MEUI_CARD_SWIPE_MIN_PX) || my * 2 >= c->h)) {
    meui_card_leave(c, MEUI_CARD_DOWN, MEUI_CARD_EV_DISMISS, now);
    return MEUI_CARD_EV_DISMISS;
  }
  // Return to the resting position after an incomplete gesture.
  c->phase = MEUI_CARD_BACK;
  c->fx = c->dx;
  c->fy = c->dy;
  c->t0 = now;
  return MEUI_CARD_EV_NONE;
}

// If the host interrupts a drag, cancel it and resume meui_card_step()
// to return the card to its resting position.
MEUI_FN void meui_card_touch_cancel(MeuiCard *c, uint32_t now) {
  if (c->phase != MEUI_CARD_DRAG) return;
  c->phase = MEUI_CARD_BACK;
  c->fx = c->dx;
  c->fy = c->dy;
  c->t0 = now;
}

// Interleaved gradient noise in fixed point, returning 0..255.
// Sample in screen coordinates to keep the dither stable during motion.
MEUI_FN int meui_ign(int x, int y) {
  uint32_t in = ((uint32_t)x * 1125917u + (uint32_t)y * 97931u) & 0xFFFFFFu;   // Q24
  return (int)((((in >> 8) * 13564u) & 0xFFFFFFu) >> 16);
}

// The top edge of card k of the stack in screen column sx (k = 0 the front
// card, 1.. the ones peeking out behind it), or 0x7FFF where it has none.
// x, w: the front card's left and width; top: its top.
MEUI_FN int meui_card_edge_y(int k, int sx, int x, int w, int top) {
  // Vertical inset of the rounded corner at each distance from the side.
  static const uint8_t cut[MEUI_CARD_RADIUS] = { 12, 8, 6, 5, 4, 3, 2, 2, 1, 1, 1, 1 };
  int l = x + k * 6, r = x + w - k * 6;   // [l, r)
  if (sx < l || sx >= r) return 0x7FFF;
  int e = sx - l < r - 1 - sx ? sx - l : r - 1 - sx;
  return top - k * MEUI_CARD_EDGE + (e < MEUI_CARD_RADIUS ? cut[e] : 0);
}

// Trace the highest edge of the stack in each column. Use six rows of
// dither around the stack and a single solid row between adjacent cards.
// Clamp every row to the framebuffer. gbitmap_get_data_row_info() does
// no bounds checking and an overrun can corrupt the glyph cache.
MEUI_FN void meui_card_shadow(GContext *ctx, GColor col, int k0, int k1, int rows,
                              int x, int w, int top, int x0, int sw, int screen_h) {
  static const uint8_t thr[MEUI_CARD_SHADOW] = { 255, 191, 128, 96, 64, 31 };
  if (top - k1 * MEUI_CARD_EDGE - rows >= screen_h) return;   // all below the screen
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  int fb_h = gbitmap_get_bounds(fb).size.h;
  int ylim = screen_h < fb_h ? screen_h : fb_h;
  int xa = x > x0 ? x : x0, xb = x + w < x0 + sw ? x + w : x0 + sw;
  for (int sx = xa; sx < xb; sx++) {
    int ey = 0x7FFF;
    for (int k = k0; k <= k1; k++) {
      int y = meui_card_edge_y(k, sx, x, w, top);
      if (y < ey) ey = y;
    }
    if (ey == 0x7FFF) continue;
    for (int r = 0; r < rows && r < MEUI_CARD_SHADOW; r++) {
      int sy = ey - 1 - r;
      if (sy < 0 || sy >= ylim) continue;
      GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)sy);
      if (sx < row.min_x || sx > row.max_x) continue;
      if (r == 0 || meui_ign(sx, sy) < thr[r]) row.data[sx] = col.argb;
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

// Card k of the stack, filled in the band's colour with the bar's rounded
// top corners, down past the screen's foot (clipped there).
MEUI_FN void meui_card_fill(GContext *ctx, GColor band, int k, int x, int w, int top,
                            int screen_h) {
  int y = top - k * MEUI_CARD_EDGE;
  if (y >= screen_h) return;
  int h = screen_h - y;
  if (h < 2 * MEUI_CARD_RADIUS) h = 2 * MEUI_CARD_RADIUS;
  graphics_context_set_fill_color(ctx, band);
  graphics_fill_rect(ctx, GRect(x + k * 6, y, w - k * 12, h), MEUI_CARD_RADIUS,
                     GCornerTopLeft | GCornerTopRight);
}

// Draw the square GColor8 photo at (px, py), clipping to the screen and
// skipping transparent pixels outside the circle.
MEUI_FN void meui_card_blit(GContext *ctx, const uint8_t *src, int d, int px, int py,
                            int x0, int sw, int screen_h) {
  if (py >= screen_h || py + d <= 0) return;
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  int fb_h = gbitmap_get_bounds(fb).size.h;
  int ylim = screen_h < fb_h ? screen_h : fb_h;
  for (int r = 0; r < d; r++) {
    int sy = py + r;
    if (sy < 0 || sy >= ylim) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)sy);
    const uint8_t *p = src + r * d;
    for (int k = 0; k < d; k++) {
      int sx = px + k;
      if (sx < x0 || sx >= x0 + sw || sx < row.min_x || sx > row.max_x) continue;
      if (p[k] & 0xC0) row.data[sx] = (uint8_t)(p[k] | 0xC0);
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}

// Clip album art to the screen and rounded top corners. Each source
// pixel covers a cell by cell square. Source row sy0 starts at py.
static int meui_card_corner_in(int dy) {
  if (dy >= MEUI_CARD_RADIUS) return 0;
  int r = MEUI_CARD_RADIUS, y = r - dy, i = 0;
  while (i < r && (r - i) * (r - i) + y * y > r * r) i++;   // left of the arc
  return i;
}
MEUI_FN void meui_card_art_put(GContext *ctx, const uint8_t *src, int sw, int sh, int cell,
                               int sy0, int px, int py, int cx, int cw, int ctop,
                               int x0, int scr_w, int screen_h) {
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (!fb) return;
  int fb_h = gbitmap_get_bounds(fb).size.h;
  int ylim = screen_h < fb_h ? screen_h : fb_h;
  int rows = sh * cell - sy0;
  for (int r = 0; r < rows; r++) {
    int y = py + r;
    if (y < 0 || y >= ylim || y < ctop) continue;
    int in = meui_card_corner_in(y - ctop);
    int lo = cx + in, hi = cx + cw - in;
    if (lo < x0) lo = x0;
    if (hi > x0 + scr_w) hi = x0 + scr_w;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, (uint16_t)y);
    const uint8_t *p = src + ((sy0 + r) / cell) * sw;
    for (int k = 0; k < sw * cell; k++) {
      int x = px + k;
      if (x < lo || x >= hi || x < row.min_x || x > row.max_x) continue;
      uint8_t v = p[k / cell];
      if (v & 0xC0) row.data[x] = (uint8_t)(v | 0xC0);
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}
// Art that puts the band to black and the text to white.
static bool meui_card_art_dark(const MeuiCard *c) {
  return c->kind == MEUI_CARD_KIND_MUSIC && c->art &&
         (c->art_style == MEUI_ART_BIG || c->art_style == MEUI_ART_FULL ||
          (c->art_style == MEUI_ART_BLUR && c->blocks));
}
// The art under the music card's text, on the band just filled.
MEUI_FN void meui_card_draw_art(GContext *ctx, const MeuiCard *c, int x, int w, int top,
                                int x0, int scr_w, int screen_h) {
  if (c->kind != MEUI_CARD_KIND_MUSIC || !c->art || !c->art_w || !c->art_h) return;
  int ch = c->h, st = c->art_style;
#ifndef MEUI_CARD_COMPACT
  if (st == MEUI_ART_BLUR && c->blocks && c->blk_w && c->blk_h) {
    int bh = c->blk_h * MEUI_ART_CELL, sy0 = bh > ch ? (bh - ch) / 2 : 0;
    meui_card_art_put(ctx, c->blocks, c->blk_w, c->blk_h, MEUI_ART_CELL, sy0, x, top,
                      x, w, top, x0, scr_w, screen_h);
  }
  bool row = (c->music & (MEUI_MUSIC_ROW | MEUI_MUSIC_OPEN)) == (MEUI_MUSIC_ROW | MEUI_MUSIC_OPEN);
  if ((st == MEUI_ART_SMALL || st == MEUI_ART_BLUR) && !row) {   // The single row needs the full width.
    meui_card_art_put(ctx, c->art, c->art_w, c->art_h, 1, 0, x + MEUI_CARD_PHOTO_X,
                      top + MEUI_CARD_PHOTO_Y, x, w, top, x0, scr_w, screen_h);
  } else if (st == MEUI_ART_BIG || st == MEUI_ART_FULL) {
#else
  if (st == MEUI_ART_BIG) {
#endif
    int cell = c->art_h <= MEUI_ART_HALF_H ? 2 : 1;      // Expand half-resolution art.
    int ah = c->art_h * cell;
    int sy0 = ah > ch ? (ah - ch) / 2 : 0;               // a shorter card: the middle rows
    meui_card_art_put(ctx, c->art, c->art_w, c->art_h, cell, sy0, x, top,
                      x, w, top, x0, scr_w, screen_h);
  }
}

// Draw the previous or next glyph centred on (cx, cy).
MEUI_FN void meui_card_skip_glyph(GContext *ctx, int dir, int cx, int cy, int s, GColor col) {
  graphics_context_set_stroke_color(ctx, col);
  graphics_context_set_fill_color(ctx, col);
  graphics_context_set_stroke_width(ctx, 1);
  int r = s / 2, tw = r;            // each triangle r wide, 2r tall
  for (int k = 0; k < 2; k++) {
    int bx = cx + dir * (k ? 0 : -tw);   // the two side by side
    for (int dy = -r; dy <= r; dy++) {
      int len = tw - (dy < 0 ? -dy : dy) * tw / r;
      if (dir > 0) graphics_draw_line(ctx, GPoint(bx, cy + dy), GPoint(bx + len, cy + dy));
      else         graphics_draw_line(ctx, GPoint(bx - len, cy + dy), GPoint(bx, cy + dy));
    }
  }
  int bar = cx + dir * (tw + 1);
  graphics_fill_rect(ctx, GRect(dir > 0 ? bar : bar - 1, cy - r, 2, s), 0, GCornerNone);
}
// ---------------------------------------------------------------------------
// Music controls, player badge and button glyphs
// ---------------------------------------------------------------------------
// A shallow bow 2 px thick, w px either side of cx: its middle on row y,
// its ends `rise` rows lower (rise > 0, an arch) or higher (< 0, a smile).
MEUI_FN void meui_card_bow(GContext *ctx, int cx, int y, int w, int rise) {
  for (int i = -w; i <= w; i++)
    graphics_fill_rect(ctx, GRect(cx + i, y + rise * i * i / (w * w), 1, 2), 0, GCornerNone);
}
// Each player's colour (GColor8) and mark, by MEUI_PLAYER_*: simple shapes in
// the app's colour, never its logo.
enum { MEUI_MARK_PLAY = 1, MEUI_MARK_RING_PLAY, MEUI_MARK_RING, MEUI_MARK_WAVES, MEUI_MARK_SMILE,
       MEUI_MARK_LETTER, MEUI_MARK_CLOUD, MEUI_MARK_DIAMOND, MEUI_MARK_BARS, MEUI_MARK_NOTE };
static const uint8_t MEUI_PLAYER_LOOK[MEUI_PLAYER_COUNT][2] = {
  { 0, 0 },
  { 0xC9, MEUI_MARK_WAVES },      // Spotify: Jaeger Green, three arches
  { 0xF0, MEUI_MARK_RING_PLAY },  // YouTube Music: red, a ring round a play sign
  { 0xF0, MEUI_MARK_PLAY },       // YouTube: red, a play sign
  { 0xF5, MEUI_MARK_RING },       // Pocket Casts: Sunset Orange, a ring and a dot
  { 0xF8, MEUI_MARK_WAVES },      // Audible: Chrome Yellow, arches
  { 0xD7, MEUI_MARK_LETTER },     // Pandora: Very Light Blue, a P
  { 0xCB, MEUI_MARK_SMILE },      // Amazon Music: Vivid Cerulean, a smile
  { 0xF4, MEUI_MARK_CLOUD },      // SoundCloud: Orange, a cloud
  { 0xC0, MEUI_MARK_DIAMOND },    // Tidal: black, a diamond
  { 0xE7, MEUI_MARK_BARS },       // Deezer: Lavender Indigo, level bars
  { 0xF1, MEUI_MARK_NOTE },       // Apple Music: Folly, a note
};
// The player's colour, or none (0) for one this kit doesn't know.
MEUI_FN uint8_t meui_card_player_argb(const MeuiCard *c) {
  return c->player < MEUI_PLAYER_COUNT ? MEUI_PLAYER_LOOK[c->player][0] : 0;
}
// The player's mark on its 18 px badge with its top left at (bx, by), in g.
MEUI_FN void meui_card_player_mark(GContext *ctx, int player, int bx, int by, GColor g) {
  int cx = bx + MEUI_CARD_BADGE / 2, cy = by + MEUI_CARD_BADGE / 2;
  graphics_context_set_fill_color(ctx, g);
  graphics_context_set_stroke_color(ctx, g);
  graphics_context_set_stroke_width(ctx, 2);
  switch (MEUI_PLAYER_LOOK[player][1]) {
    case MEUI_MARK_PLAY:
      meui_vcr_glyph(ctx, MEUI_VCR_PLAY, cx + 2, cy, 10, g);
      break;
    case MEUI_MARK_RING_PLAY:
      graphics_draw_circle(ctx, GPoint(cx, cy), 6);
      meui_vcr_glyph(ctx, MEUI_VCR_PLAY, cx + 1, cy, 6, g);
      break;
    case MEUI_MARK_RING:
      graphics_draw_circle(ctx, GPoint(cx, cy), 6);
      graphics_fill_circle(ctx, GPoint(cx, cy), 2);
      break;
    case MEUI_MARK_WAVES:
      for (int k = 0; k < 3; k++) meui_card_bow(ctx, cx, cy - 5 + 4 * k, 6 - k, 2);
      break;
    case MEUI_MARK_SMILE:
      meui_card_bow(ctx, cx - 1, cy + 3, 6, -4);
      graphics_fill_rect(ctx, GRect(cx + 3, cy - 2, 4, 2), 0, GCornerNone);
      break;
    case MEUI_MARK_LETTER:
      graphics_context_set_text_color(ctx, g);
      graphics_draw_text(ctx, "P", fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                         GRect(bx, by - 4, MEUI_CARD_BADGE, 20), GTextOverflowModeFill, GTextAlignmentCenter, NULL);
      break;
    case MEUI_MARK_CLOUD:
      graphics_fill_circle(ctx, GPoint(cx - 3, cy + 1), 3);
      graphics_fill_circle(ctx, GPoint(cx + 2, cy - 1), 4);
      graphics_fill_rect(ctx, GRect(cx - 6, cy + 1, 13, 4), 1, GCornersBottom);
      break;
    case MEUI_MARK_DIAMOND:
      for (int dy = -5; dy <= 5; dy++) {
        int hw = 5 - (dy < 0 ? -dy : dy);
        graphics_fill_rect(ctx, GRect(cx - hw, cy + dy, 2 * hw + 1, 1), 0, GCornerNone);
      }
      break;
    case MEUI_MARK_BARS:
      for (int k = 0; k < 4; k++) {
        int bh = k == 0 ? 4 : k == 1 ? 9 : k == 2 ? 6 : 11;
        graphics_fill_rect(ctx, GRect(cx - 6 + 3 * k + (k > 1), cy + 5 - bh, 2, bh), 0, GCornerNone);
      }
      break;
    case MEUI_MARK_NOTE:
      graphics_fill_circle(ctx, GPoint(cx - 2, cy + 3), 3);
      graphics_fill_rect(ctx, GRect(cx, cy - 6, 2, 10), 0, GCornerNone);
      graphics_fill_rect(ctx, GRect(cx, cy - 6, 5, 2), 0, GCornerNone);
      break;
  }
  graphics_context_set_stroke_width(ctx, 1);
}
// A speaker centred on (cx, cy), its cone n px long, and right of it a plus
// (sign > 0), a minus (< 0) or nothing (0): the Volume set's keys on an app's
// button bar (n 5), and the volume bar's sign (n 3).
MEUI_FN void meui_card_vol_glyph(GContext *ctx, int cx, int cy, int sign, int n, GColor col) {
  graphics_context_set_fill_color(ctx, col);
  graphics_context_set_stroke_color(ctx, col);
  graphics_context_set_stroke_width(ctx, 1);
  int x = cx - (sign ? 9 : (n + 3) / 2);
  graphics_fill_rect(ctx, GRect(x, cy - n / 2, 3, n), 0, GCornerNone);   // the box
  for (int i = 0; i < n; i++)                                             // the cone
    graphics_draw_line(ctx, GPoint(x + 3 + i, cy - n / 2 - i), GPoint(x + 3 + i, cy + n / 2 + i));
  if (!sign) return;
  graphics_fill_rect(ctx, GRect(x + n + 6, cy - 1, 8, 2), 0, GCornerNone);
  if (sign > 0) graphics_fill_rect(ctx, GRect(x + n + 9, cy - 4, 2, 8), 0, GCornerNone);
}
// A jump back (dir -1) or ahead (+1): a round arrow with the seconds (text)
// in it, centred on (cx, cy). The Skip set's keys on an app's button bar.
MEUI_FN void meui_card_jump_glyph(GContext *ctx, int cx, int cy, int dir, const char *text, GColor col) {
  const int r = 11;
  graphics_context_set_fill_color(ctx, col);
  graphics_context_set_stroke_color(ctx, col);
  graphics_context_set_stroke_width(ctx, 2);
  graphics_draw_arc(ctx, GRect(cx - r, cy - r, 2 * r + 1, 2 * r + 1), GOvalScaleModeFitCircle,
                    dir < 0 ? 0 : DEG_TO_TRIGANGLE(70), dir < 0 ? DEG_TO_TRIGANGLE(290) : TRIG_MAX_ANGLE);
  graphics_context_set_stroke_width(ctx, 1);
  for (int k = -1; k <= 4; k++) {   // the arrowhead at 12 o'clock, into the gap
    int hh = (4 - k) * 4 / 5;
    graphics_draw_line(ctx, GPoint(cx + dir * k, cy - r - hh), GPoint(cx + dir * k, cy - r + hh));
  }
  graphics_context_set_text_color(ctx, col);
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD),
                     GRect(cx - 12, cy - 9, 24, 16), GTextOverflowModeFill, GTextAlignmentCenter, NULL);
}
// Seconds as m:ss, or h:mm:ss from an hour, into buf (9 bytes).
MEUI_FN void meui_card_mmss(char *buf, int s) {
  int h = s / 3600, m = (s / 60) % 60, i = 0;
  s %= 60;
  if (h) {
    if (h > 9) buf[i++] = (char)('0' + h / 10 % 10);
    buf[i++] = (char)('0' + h % 10);
    buf[i++] = ':';
    buf[i++] = (char)('0' + m / 10);
  } else if (m > 9) {
    buf[i++] = (char)('0' + m / 10);
  }
  buf[i++] = (char)('0' + m % 10);
  buf[i++] = ':';
  buf[i++] = (char)('0' + s / 10);
  buf[i++] = (char)('0' + s % 10);
  buf[i] = '\0';
}
// The open card's rows under its keys (MeuiCard.ctl): the time line, the
// position and the length either side of a bar filled in the Pebble music
// app's red, and the volume bar. The one the app's buttons are on is drawn
// in acc (its knob, or a thicker bar). Between x and rx.
MEUI_FN void meui_card_draw_ctl(GContext *ctx, const MeuiCard *c, GColor ink, GColor acc,
                                GColor face, int x, int rx, int top) {
  int y = top + MEUI_CARD_MUSIC_CTL_Y;
  if (c->ctl & MEUI_CTL_TIME) {
    GFont f = fonts_get_system_font(FONT_KEY_GOTHIC_14_BOLD);
    char a[9], b[9];
    int pos = c->dur_s && c->pos_s > c->dur_s ? c->dur_s : c->pos_s;
    meui_card_mmss(a, pos);
    GRect box = GRect(x, y - 3, 48, 16);
    int aw = graphics_text_layout_get_content_size(a, f, box, GTextOverflowModeFill, GTextAlignmentLeft).w;
    graphics_context_set_text_color(ctx, (c->ctl & MEUI_CTL_SCRUB) ? GColorRed : ink);
    graphics_draw_text(ctx, a, f, box, GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    int bx = x + aw + 5, be = rx;
    if (c->dur_s) {
      meui_card_mmss(b, c->dur_s);
      box = GRect(rx - 48, y - 3, 48, 16);
      be = rx - graphics_text_layout_get_content_size(b, f, box, GTextOverflowModeFill, GTextAlignmentRight).w - 5;
      graphics_context_set_text_color(ctx, ink);
      graphics_draw_text(ctx, b, f, box, GTextOverflowModeFill, GTextAlignmentRight, NULL);
    }
    int bw = be > bx ? be - bx : 0, fw = c->dur_s ? (int)((int32_t)bw * pos / c->dur_s) : 0;
    graphics_context_set_fill_color(ctx, face);
    graphics_fill_rect(ctx, GRect(bx, y + 4, bw, 4), 2, GCornersAll);
    if (fw > 0) {
      graphics_context_set_fill_color(ctx, GColorRed);
      graphics_fill_rect(ctx, GRect(bx, y + 4, fw, 4), 2, GCornersAll);
    }
    if (c->ctl & (MEUI_CTL_ON_TIME | MEUI_CTL_SCRUB)) {
      graphics_context_set_fill_color(ctx, acc);
      graphics_fill_circle(ctx, GPoint(bx + fw, y + 5), 4);
    }
    y += MEUI_CARD_MUSIC_TIME_H;
  }
  if (c->ctl & MEUI_CTL_VOL) {
    bool on = c->ctl & MEUI_CTL_ON_VOL;
    meui_card_vol_glyph(ctx, x + 4, y + 5, 0, 3, ink);
    int bx = x + 13, bw = rx - bx, bh = on ? 6 : 4;
    int v = c->vol > c->vol_max ? c->vol_max : c->vol;
    int fw = c->vol_max ? bw * v / c->vol_max : 0;
    graphics_context_set_fill_color(ctx, face);
    graphics_fill_rect(ctx, GRect(bx, y + 5 - bh / 2, bw, bh), bh / 2, GCornersAll);
    if (fw > 0) {
      graphics_context_set_fill_color(ctx, on ? acc : ink);
      graphics_fill_rect(ctx, GRect(bx, y + 5 - bh / 2, fw, bh), bh / 2, GCornersAll);
    }
  }
}
// ---------------------------------------------------------------------------
// Single-row controls for an expanded music card
// ---------------------------------------------------------------------------
// The row's left and width for a card at x, w wide (short of keys_in).
MEUI_FN int meui_card_row_x(int x) { return x + MEUI_CARD_MUSIC_ROW_X; }
MEUI_FN int meui_card_row_w(const MeuiCard *c, int w) {
  return w - c->keys_in - 2 * MEUI_CARD_MUSIC_ROW_X;
}
// The width of the Skip row's times: room for h:mm:ss from an hour.
MEUI_FN int meui_card_seek_lw(const MeuiCard *c) { return c->dur_s >= 3600 ? 42 : 30; }
// The Skip row's seek bar for a card at x: its left and width.
MEUI_FN void meui_card_seek_bar(const MeuiCard *c, int x, int w, int *bx, int *bw) {
  int lw = meui_card_seek_lw(c);
  *bx = meui_card_row_x(x) + lw + 4;
  *bw = meui_card_row_w(c, w) - 2 * (lw + 4);
}
// Where in the song (s) screen x falls on the Skip row's seek bar, for a
// finger dragging its knob (MEUI_MUSIC_KEY_SEEK); -1 when the length isn't
// known. w: the screen's width.
MEUI_FN int meui_card_seek_s(const MeuiCard *c, int x, int w) {
  int bx, bw;
  meui_card_seek_bar(c, c->dx, w, &bx, &bw);
  if (!c->dur_s || bw <= 0) return -1;
  int v = x - bx;
  if (v < 0) v = 0;
  if (v > bw) v = bw;
  return (int)((int32_t)v * c->dur_s / bw);
}
// A key of the row: a rounded face, lit in net while pressed.
MEUI_FN void meui_card_row_key(GContext *ctx, int x, int y, int w, bool lit, GColor face, GColor net) {
  graphics_context_set_fill_color(ctx, lit ? net : face);
  graphics_fill_rect(ctx, GRect(x, y, w, MEUI_CARD_MUSIC_ROW_KH), 6, GCornersAll);
}
// The one row's contents: the song and artist on one line, the set's row,
// the progress line. ne: where the line ends (the badge).
MEUI_FN void meui_card_draw_row(GContext *ctx, const MeuiCard *c, GColor band, GColor ink,
                                GColor net, int x, int w, int top, int ne) {
  bool nothing = c->music & MEUI_MUSIC_NOTHING, playing = c->music & MEUI_MUSIC_PLAYING;
  bool light = meui_card_ink(band).argb == GColorBlack.argb;
  GColor face = light ? GColorLightGray : GColorDarkGray;
  GColor dim = light ? GColorDarkGray : GColorLightGray;
  GColor acc = meui_card_ring(net, band) ? ink : net;
  // "Song - Artist": the song in bold, then the artist where there's room.
  GFont fb = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD), fr = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  int tx = x + MEUI_CARD_MUSIC_ROW_X, tw = ne - tx;
  const char *song = nothing ? "Nothing playing" : c->sender;
  GRect box = GRect(tx, top - 2, tw, 22);
  int sw = graphics_text_layout_get_content_size(song, fb, box, GTextOverflowModeTrailingEllipsis,
                                                 GTextAlignmentLeft).w;
  graphics_context_set_text_color(ctx, ink);
  graphics_draw_text(ctx, song, fb, box, GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  if (!nothing && c->text[0] && sw + 24 < tw) {
    char line[MEUI_CARD_SENDER_LEN + 4];
    line[0] = ' '; line[1] = (char)0xC2; line[2] = (char)0xB7; line[3] = ' ';   // " . "
    int i = 0;
    while (i < MEUI_CARD_SENDER_LEN - 1 && c->text[i]) { line[4 + i] = c->text[i]; i++; }
    line[4 + i] = '\0';
    graphics_draw_text(ctx, line, fr, GRect(tx + sw, top - 2, tw - sw, 22),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  }
  int rx = meui_card_row_x(x), rw = meui_card_row_w(c, w), ry = top + MEUI_CARD_MUSIC_ROW_Y;
  const int kh = MEUI_CARD_MUSIC_ROW_KH, gap = MEUI_CARD_MUSIC_ROW_GAP;
  if (rw <= 3 * kh) return;
  if (c->ctl & MEUI_CTL_ON_VOL) {   // - [speaker ====      ] +
    for (int k = 0; k < 2; k++) {
      int kx = k ? rx + rw - kh : rx;
      bool lit = c->key == (k ? MEUI_MUSIC_KEY_VOL_UP : MEUI_MUSIC_KEY_VOL_DOWN);
      meui_card_row_key(ctx, kx, ry, kh, lit, face, net);
      GColor g = lit ? meui_card_ink(net) : ink;
      graphics_context_set_fill_color(ctx, g);
      graphics_fill_rect(ctx, GRect(kx + kh / 2 - 5, ry + kh / 2 - 1, 10, 2), 0, GCornerNone);
      if (k) graphics_fill_rect(ctx, GRect(kx + kh / 2 - 1, ry + kh / 2 - 5, 2, 10), 0, GCornerNone);
    }
    int sx = rx + kh + gap;
    meui_card_vol_glyph(ctx, sx + 3, ry + kh / 2, 0, 3, ink);
    int bx = sx + 10, bw = rx + rw - kh - gap - bx;
    int v = c->vol > c->vol_max ? c->vol_max : c->vol;
    int fw = c->vol_max && bw > 0 ? bw * v / c->vol_max : 0;
    graphics_context_set_fill_color(ctx, face);
    graphics_fill_rect(ctx, GRect(bx, ry + kh / 2 - 3, bw, 6), 3, GCornersAll);
    if (fw > 0) {
      graphics_context_set_fill_color(ctx, acc);
      graphics_fill_rect(ctx, GRect(bx, ry + kh / 2 - 3, fw, 6), 3, GCornersAll);
    }
  } else if (c->ctl & MEUI_CTL_ON_TIME) {   // 1:16 ====o------ 3:43
    GFont f = fonts_get_system_font(FONT_KEY_GOTHIC_14);
    char a[9], b[9];
    int pos = c->dur_s && c->pos_s > c->dur_s ? c->dur_s : c->pos_s, lw = meui_card_seek_lw(c);
    meui_card_mmss(a, pos);
    graphics_context_set_text_color(ctx, (c->ctl & MEUI_CTL_SCRUB) ? GColorRed : ink);
    graphics_draw_text(ctx, a, f, GRect(rx, ry + 3, lw, 18), GTextOverflowModeFill, GTextAlignmentLeft, NULL);
    if (c->dur_s) {
      meui_card_mmss(b, c->dur_s);
      graphics_context_set_text_color(ctx, ink);
      graphics_draw_text(ctx, b, f, GRect(rx + rw - lw, ry + 3, lw, 18), GTextOverflowModeFill,
                         GTextAlignmentRight, NULL);
    }
    int bx, bw;
    meui_card_seek_bar(c, x, w, &bx, &bw);
    if (bw > 0) {
      int fw = c->dur_s ? (int)((int32_t)bw * pos / c->dur_s) : 0;
      graphics_context_set_fill_color(ctx, face);
      graphics_fill_rect(ctx, GRect(bx, ry + kh / 2 - 2, bw, 4), 2, GCornersAll);
      if (fw > 0) {
        graphics_context_set_fill_color(ctx, GColorRed);
        graphics_fill_rect(ctx, GRect(bx, ry + kh / 2 - 2, fw, 4), 2, GCornersAll);
      }
      graphics_context_set_fill_color(ctx, acc);
      graphics_fill_circle(ctx, GPoint(bx + fw, ry + kh / 2), 6);
    }
  } else {   // |<<  ||  >>|
    int kw = (rw - 2 * gap) / 3;
    for (int k = 0; k < 3; k++) {
      int key = MEUI_MUSIC_KEY_PREV + k, kx = rx + k * (kw + gap);
      bool can = !nothing && (key == MEUI_MUSIC_KEY_PLAY ||
                 (c->music & (key == MEUI_MUSIC_KEY_PREV ? MEUI_MUSIC_CAN_PREV : MEUI_MUSIC_CAN_NEXT)));
      bool lit = c->key == key;
      meui_card_row_key(ctx, kx, ry, kw, lit, face, net);
      GColor g = lit ? meui_card_ink(net) : can ? ink : dim;
      int cx = kx + kw / 2, cy = ry + kh / 2;
      if (key == MEUI_MUSIC_KEY_PLAY) meui_vcr_glyph(ctx, playing ? MEUI_VCR_PAUSE : MEUI_VCR_PLAY, cx + (playing ? 0 : 2), cy, 12, g);
      else meui_card_skip_glyph(ctx, key == MEUI_MUSIC_KEY_PREV ? -1 : 1, cx, cy, 12, g);
    }
  }
  // The progress line along the foot, when the time line isn't the row.
  if ((c->ctl & MEUI_CTL_TIME) && !(c->ctl & MEUI_CTL_ON_TIME) && c->dur_s) {
    int ly = top + c->h - MEUI_CARD_MUSIC_LINE_H;
    int pos = c->pos_s > c->dur_s ? c->dur_s : c->pos_s;
    graphics_context_set_fill_color(ctx, face);
    graphics_fill_rect(ctx, GRect(x, ly, w, MEUI_CARD_MUSIC_LINE_H), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorRed);
    graphics_fill_rect(ctx, GRect(x, ly, (int)((int32_t)w * pos / c->dur_s), MEUI_CARD_MUSIC_LINE_H),
                       0, GCornerNone);
  }
}
// Draw track information and playback controls. A known player supplies
// the badge and accent colour. Otherwise the badge shows playback state.
MEUI_FN void meui_card_draw_music(GContext *ctx, const MeuiCard *c, GColor band, GColor ink,
                                  GColor net, int x, int w, int top) {
  bool nothing = c->music & MEUI_MUSIC_NOTHING, playing = c->music & MEUI_MUSIC_PLAYING;
  int bx = x + w - MEUI_CARD_BADGE_X - MEUI_CARD_BADGE, by = top + MEUI_CARD_BADGE_Y;
#ifndef MEUI_CARD_COMPACT
  uint8_t pa = meui_card_player_argb(c);
  if (pa) net.argb = pa;
#else
  const uint8_t pa = 0;
#endif
  int in = 0;
  if (pa && meui_card_ring(net, band)) {   // a badge that would melt into the band: a ring
    graphics_context_set_fill_color(ctx, ink);
    graphics_fill_rect(ctx, GRect(bx, by, MEUI_CARD_BADGE, MEUI_CARD_BADGE), MEUI_CARD_BADGE_R, GCornersAll);
    in = 1;
  }
  graphics_context_set_fill_color(ctx, net);
  graphics_fill_rect(ctx, GRect(bx + in, by + in, MEUI_CARD_BADGE - 2 * in, MEUI_CARD_BADGE - 2 * in),
                     MEUI_CARD_BADGE_R - in, GCornersAll);
  if (pa) meui_card_player_mark(ctx, c->player, bx, by, meui_card_ink(net));
  else meui_vcr_glyph(ctx, playing ? MEUI_VCR_PAUSE : MEUI_VCR_PLAY, bx + MEUI_CARD_BADGE / 2 + (playing ? 1 : 2),
                      by + MEUI_CARD_BADGE / 2, 10, meui_card_ink(net));
  int tx = x + MEUI_CARD_MARGIN, ne = bx - MEUI_CARD_BADGE_GAP;
#ifndef MEUI_CARD_COMPACT
  if ((c->music & (MEUI_MUSIC_ROW | MEUI_MUSIC_OPEN)) == (MEUI_MUSIC_ROW | MEUI_MUSIC_OPEN)) {
    meui_card_draw_row(ctx, c, band, ink, net, x, w, top, ne);
    return;
  }
#endif
  // Offset the text for a thumbnail or the faded edge of large artwork.
  if (c->art && c->art_w) {
    if (c->art_style == MEUI_ART_SMALL || c->art_style == MEUI_ART_BLUR)
      tx = x + MEUI_CARD_PHOTO_X + c->art_w + MEUI_CARD_PHOTO_GAP;
    else if (c->art_style == MEUI_ART_BIG)
      tx = x + MEUI_ART_BIG_TX;
  }
  graphics_context_set_text_color(ctx, ink);
  graphics_draw_text(ctx, nothing ? "Nothing playing" : c->sender, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                     GRect(tx, top - 4, ne - tx, 34), GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  if (!nothing && c->text[0])
    graphics_draw_text(ctx, c->text, fonts_get_system_font(FONT_KEY_GOTHIC_24),
                       GRect(tx, top + MEUI_CARD_TEXT_Y, x + MEUI_CARD_MARGIN + meui_card_text_w(w) - tx, 30),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  if (!(c->music & MEUI_MUSIC_OPEN)) return;
#if !defined(MEUI_CARD_ROW_ONLY)
  // The standard layout shows all three playback keys. The accent marks
  // the active key and grey indicates an unavailable action.
  bool light = meui_card_ink(band).argb == GColorBlack.argb;
  GColor face = light ? GColorLightGray : GColorDarkGray;
  int kx = x + MEUI_CARD_MARGIN, kw = (w - 2 * MEUI_CARD_MARGIN - c->keys_in) / 3;
  int ky = top + MEUI_CARD_MUSIC_KEYS_Y, kh = MEUI_CARD_MUSIC_KEY_H;
  for (int k = 0; k < 3; k++) {
    int key = MEUI_MUSIC_KEY_PREV + k;
    bool can = !nothing && (key == MEUI_MUSIC_KEY_PLAY ||
               (c->music & (key == MEUI_MUSIC_KEY_PREV ? MEUI_MUSIC_CAN_PREV : MEUI_MUSIC_CAN_NEXT)));
    bool lit = c->key == key;
    graphics_context_set_fill_color(ctx, lit ? net : face);
    graphics_fill_rect(ctx, GRect(kx + k * kw + 2, ky, kw - 4, kh), 6, GCornersAll);
    GColor g = lit ? meui_card_ink(net) : can ? ink : (light ? GColorDarkGray : GColorLightGray);
    int cx = kx + k * kw + kw / 2, cy = ky + kh / 2;
    if (key == MEUI_MUSIC_KEY_PLAY) meui_vcr_glyph(ctx, playing ? MEUI_VCR_PAUSE : MEUI_VCR_PLAY, cx + (playing ? 0 : 2), cy, 16, g);
    else meui_card_skip_glyph(ctx, key == MEUI_MUSIC_KEY_PREV ? -1 : 1, cx, cy, 14, g);
  }
  // Align the progress and volume bars with the keys.
#ifndef MEUI_CARD_COMPACT
  if (c->ctl & (MEUI_CTL_TIME | MEUI_CTL_VOL))
    meui_card_draw_ctl(ctx, c, ink, meui_card_ring(net, band) ? ink : net, face,
                       kx + 2, kx + 3 * kw - 2, top);
#endif

#endif
}
// Draw from a full-screen layer. The shadow uses framebuffer coordinates.
// The card starts at x0, spans w pixels and rests against screen_h.
MEUI_FN void meui_card_draw(GContext *ctx, const MeuiCard *c, const MeuiCardStyle *st,
                            int x0, int w, int screen_h) {
  if (c->phase == MEUI_CARD_HIDDEN) return;
  int top = screen_h - c->h + c->dy;
  int x = x0 + c->dx;
  int more = c->count > 1 ? c->count - 1 : 0;
  int edges = more > MEUI_CARD_EDGES ? MEUI_CARD_EDGES : more;
  if (top - edges * MEUI_CARD_EDGE - MEUI_CARD_SHADOW >= screen_h) return;   // waiting below
  // The host sets the palette and each message supplies its badge colour.
  GColor band = meui_card_bg(st);
  GColor ink = meui_card_fg(st, band);
  GColor net = meui_card_net(c);
  if (meui_card_art_dark(c)) { band = GColorBlack; ink = GColorWhite; }
  graphics_context_set_antialiased(ctx, true);
  // Draw the outer shadow once, then paint from back to front. A thin
  // separator keeps adjacent cards of the same colour distinct.
  meui_card_shadow(ctx, st->rule, 0, edges, MEUI_CARD_SHADOW, x, w, top, x0, w, screen_h);
  for (int k = edges; k >= 0; k--) {
    if (k < edges) meui_card_shadow(ctx, st->rule, k, k, 1, x, w, top, x0, w, screen_h);
    meui_card_fill(ctx, band, k, x, w, top, screen_h);
  }
  if (c->kind == MEUI_CARD_KIND_MUSIC) {
    meui_card_draw_art(ctx, c, x, w, top, x0, w, screen_h);
    meui_card_draw_music(ctx, c, band, ink, net, x, w, top);
    return;
  }
  // Align the badge with the sender.
  int bx = x + w - MEUI_CARD_BADGE_X - MEUI_CARD_BADGE;
  meui_card_badge(ctx, net, band, ink, bx, top + MEUI_CARD_BADGE_Y);
  int ne = bx - MEUI_CARD_BADGE_GAP;   // where the sender's row ends
  // "+N" between the sender and the badge once more are waiting than the
  // edges show.
  int tx = x + MEUI_CARD_MARGIN, tw = meui_card_text_w(w), pw = 0;
  if (more > MEUI_CARD_EDGES) {
    char plus[4];
    int n = more > 99 ? 99 : more, i = 0;
    plus[i++] = '+';
    if (n >= 10) plus[i++] = (char)('0' + n / 10);
    plus[i++] = (char)('0' + n % 10);
    plus[i] = 0;
    pw = 30;
    graphics_context_set_text_color(ctx, ink);
    graphics_draw_text(ctx, plus, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                       GRect(ne - pw, top + 6, pw, 22),
                       GTextOverflowModeFill, GTextAlignmentRight, NULL);
  }
  // Reserve the full photo slot even when the image is smaller.
  int d = meui_card_photo_d(c);
  int nx = tx;
  if (d) {
    int in = (MEUI_CARD_PHOTO_D - d) / 2;
    meui_card_blit(ctx, c->photo, d, x + MEUI_CARD_PHOTO_X + in,
                   top + MEUI_CARD_PHOTO_Y + in, x0, w, screen_h);
    nx = x + MEUI_CARD_PHOTO_TX;
  }
  int nw = tx + tw - nx;
  // Leave room for the badge and overflow count beside the sender.
  graphics_context_set_text_color(ctx, ink);
  graphics_draw_text(ctx, c->sender, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD),
                     GRect(nx, top - 4, ne - pw - nx, 34),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  // Pad the text box so the last line and any ellipsis remain visible.
  int fi = c->font < MEUI_CARD_FONTS ? c->font : MEUI_CARD_FONTS - 1;
  GFont f = meui_card_font(fi);
  int lh = meui_card_lh(f), up = MEUI_CARD_FONT_UP[fi], ty = top + MEUI_CARD_TEXT_Y - up;
  if (!d) {
    graphics_draw_text(ctx, c->text, f, GRect(tx, ty, tw, MEUI_CARD_FONT_LINES[fi] * lh + 4 + up),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    return;
  }
  // Use the saved break beside the photo and the full width below it.
  char line[MEUI_CARD_TEXT_LEN];
  meui_card_head(line, c->text, c->brk);
  graphics_draw_text(ctx, line, f, GRect(nx, ty, nw, lh + 4 + up),
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
  const char *rest = meui_card_skip(c->text + c->brk);
  if (*rest && MEUI_CARD_FONT_LINES[fi] > 1)
    graphics_draw_text(ctx, rest, f, GRect(tx, ty + lh, tw, (MEUI_CARD_FONT_LINES[fi] - 1) * lh + 4 + up),
                       GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ----------------------------------------------------------------------------
// Music card motion. The host handles playback commands.
// ----------------------------------------------------------------------------

// Default hold time after a track change or control press.
MEUI_FN uint32_t meui_card_music_ms(const MeuiCard *c) {
  return c->music & MEUI_MUSIC_NOTHING ? MEUI_CARD_MUSIC_IDLE_MS
       : c->music & MEUI_MUSIC_OPEN    ? MEUI_CARD_MUSIC_OPEN_MS
                                       : MEUI_CARD_MUSIC_POP_MS;
}
// Keep the top edge in place when the height changes, then animate it to
// its new position. Leave an entrance, drag or exit in progress alone.
// Pass the previous height and resume meui_card_step() afterwards.
MEUI_FN void meui_card_regrow(MeuiCard *c, int old_h, uint32_t now) {
  if (c->phase != MEUI_CARD_UP && c->phase != MEUI_CARD_BACK) return;
  c->dy = (int16_t)(c->dy + c->h - old_h);
  if (!c->dx && !c->dy) return;
  c->fx = c->dx;
  c->fy = c->dy;
  c->phase = MEUI_CARD_BACK;
  c->t0 = now;
}
// Fit the new layout, animate the height change and reset the deadline.
MEUI_FN void meui_card_music_settle(MeuiCard *c, bool open, int w, uint32_t now) {
  int old_h = c->h;
  if (open) c->music |= MEUI_MUSIC_OPEN;
  else c->music &= (uint8_t)~MEUI_MUSIC_OPEN;
  meui_card_fit(c, w);
  meui_card_regrow(c, old_h, now);
  meui_card_hold(c, now, meui_card_music_ms(c));
}
// For a pull from the bottom edge, pass the height currently visible in
// pixels. Draw the expanded layout as it comes into view. On release,
// pass a negative value to settle the card and resume meui_card_step().
// Return false if the current card cannot handle the pull.
MEUI_FN bool meui_card_pull(MeuiCard *c, int shown, int w, uint32_t now) {
  if (c->kind != MEUI_CARD_KIND_MUSIC) return false;
  if (shown >= 0) {
    if (c->phase == MEUI_CARD_HIDDEN || c->phase == MEUI_CARD_OUT) return false;
    c->music |= MEUI_MUSIC_OPEN;
    int h = meui_card_music_open_h(c), dy = h - shown;
    c->h = (int16_t)h;   // the sheet the finger pulls (fit puts it right when let go)
    c->dx = 0;
    c->dy = (int16_t)(dy < 0 ? 0 : dy > h + MEUI_CARD_SHADOW ? h + MEUI_CARD_SHADOW : dy);
    c->phase = MEUI_CARD_UP;
    return true;
  }
  if (c->phase != MEUI_CARD_UP) return false;
  // Use the midpoint for the short distance between the two row heights.
  int open_px = (c->music & MEUI_MUSIC_ROW) ? (MEUI_CARD_MUSIC_H + MEUI_CARD_MUSIC_ROW_H) / 2
                                            : MEUI_CARD_MUSIC_PULL_OPEN;
  meui_card_music_settle(c, c->h - c->dy >= open_px, w, now);
  return true;
}
// Use this wrapper in place of meui_card_touch() for drag-to-expand.
// The bottom edge stays anchored as the height follows the finger.
// Release at or beyond the midpoint to expand, or earlier to collapse.
// Horizontal gestures and taps use the usual card events. Redraw on
// every touch and resume meui_card_step() on release.
MEUI_FN int meui_card_music_touch(MeuiCard *c, int type, int x, int y, uint32_t now, int w) {
  int ev = meui_card_touch(c, type, x, y, now, w);
  if (type == MEUI_CARD_TOUCH_DOWN)   // Track expansion (1) or single-row collapse (2).
    c->grow = c->kind != MEUI_CARD_KIND_MUSIC ? 0 : !(c->music & MEUI_MUSIC_OPEN) ? 1
            : (c->music & MEUI_MUSIC_ROW) ? 2 : 0;
  if (c->grow && c->axis == 1) c->grow = 0;   // Horizontal gestures use paging.
  if (c->grow == 2 && c->axis == 2 && (type == MEUI_CARD_TOUCH_MOVE || type == MEUI_CARD_TOUCH_UP)) {
    // A downward drag first collapses the row, then moves the card.
    // A short drag leaves it collapsed. A dismissal takes precedence.
    int open_h = meui_card_music_open_h(c), span = open_h - MEUI_CARD_MUSIC_H;
    int down = y - c->ty0, s;
    if (down < 0) down = 0;
    s = down < span ? down : span;
    if (ev == MEUI_CARD_EV_DISMISS) { c->grow = 0; return ev; }
    c->h = (int16_t)(open_h - s);
    c->dy = (int16_t)(c->dy - s);   // meui_card_touch moved it the whole way down
    if (type == MEUI_CARD_TOUCH_MOVE) return MEUI_CARD_EV_NONE;
    c->grow = 0;
    meui_card_music_settle(c, false, w, now);
    return MEUI_CARD_EV_NONE;
  }
  if (c->grow == 1 && c->axis == 2 && (type == MEUI_CARD_TOUCH_MOVE || type == MEUI_CARD_TOUCH_UP)) {
    int span = meui_card_music_open_h(c) - MEUI_CARD_MUSIC_H, up = c->ty0 - y;
    int grow = up < 0 ? 0 : up > span ? span : up;
    if (type == MEUI_CARD_TOUCH_MOVE) {
      c->music |= MEUI_MUSIC_OPEN;   // its keys, coming up with it
      c->h = (int16_t)(MEUI_CARD_MUSIC_H + grow);
      return MEUI_CARD_EV_NONE;
    }
    c->grow = 0;
    meui_card_music_settle(c, grow * 2 >= span, w, now);
    return MEUI_CARD_EV_NONE;
  }
  if (type == MEUI_CARD_TOUCH_UP) c->grow = 0;
  return ev;
}
