// MirrorApps Cards for Pebble. Public types and inline helpers.
// Copyright (c) 2026 Dan McCarthy. All rights reserved.
#pragma once
#include <pebble.h>
#define MEUI_CARDS_VERSION "1.3.0"
#define MEUI_HAS_CARD 1                   // Message cards
#define MEUI_HAS_CARD_COLOR 1             // Network colour
#define MEUI_HAS_CARD_BAR 1               // Delayed entry via MeuiCard.wait
#define MEUI_HAS_CARD_PHOTO 1             // Sender photo
#define MEUI_HAS_CARD_BADGE 1             // Network badge and host colours
#define MEUI_HAS_CARD_SHAKE 1             // Shake dismissal
#define MEUI_HAS_CARD_FONTS 1             // Automatic font selection
#define MEUI_HAS_CARD_PAGES 1             // Message paging
#define MEUI_HAS_CARD_MUSIC 1             // Music cards
#define MEUI_HAS_CARD_ART 1               // Album art
#define MEUI_HAS_CARD_ART_HALF 1          // Half-resolution BIG and FULL art
#define MEUI_HAS_CARD_PULL 1              // Drag to expand or collapse
#define MEUI_HAS_CARD_CTL 1               // Playback progress, volume and player badge
#define MEUI_HAS_CARD_ROW 1               // Single row of music controls

// Playback glyphs.
#ifndef MEUI_VCR_GLYPHS_DEFINED
#define MEUI_VCR_GLYPHS_DEFINED
enum { MEUI_VCR_PLAY = 0, MEUI_VCR_STOP = 1, MEUI_VCR_PAUSE = 2 };
#endif

#define MEUI_MT_TAP_MAX_MS       300
#define MEUI_MT_SWIPE_MIN_PX     30
#define MEUI_MT_SWIPE_MAX_MS     300

// Message cards

// Keep a zero-initialized MeuiCard in the host. Fill the message fields and
// call meui_card_put() to measure the text and start the animation. A new
// message replaces the current text and increments the stack indicator.
// The host retains earlier messages and handles requests to page through them.

// Use the same millisecond clock for all calls. Redraw after each
// meui_card_step() and schedule the next step only for a nonzero delay.
// The drawing layer must cover the screen for direct framebuffer access.

// Messages stay visible until dismissed. Check meui_card_shake_ok() to avoid
// dismissing a new message when the wearer raises their wrist to read it.
#define MEUI_CARD_SENDER_LEN  33    // UTF-8 bytes including the NUL terminator
#define MEUI_CARD_TEXT_LEN    121   // UTF-8 bytes including the NUL terminator
#define MEUI_CARD_H           55    // Minimum height with a photo
#define MEUI_CARD_H2          79    // Legacy two-line height
#define MEUI_CARD_RADIUS      18
#define MEUI_CARD_SHADOW      6     // Shadow height in pixels
#define MEUI_CARD_RULE        2     // Reserved for compatibility
#define MEUI_CARD_MARGIN      5
#define MEUI_CARD_BOX         34    // Reserved for compatibility
#define MEUI_CARD_EDGE        4     // how far one waiting card peeks out above
#define MEUI_CARD_EDGES       2     // at most this many edges, then "+N"
#define MEUI_CARD_SHOW_MS     6000  // Delay before a shake can dismiss the card
#define MEUI_CARD_FRAME_MS    33    // Animation frame interval
#define MEUI_CARD_IN_FRAMES   7     // 231 ms in
#define MEUI_CARD_OUT_MS      165   // out, down or sideways
#define MEUI_CARD_BACK_MS     132   // a short drag springing back
#define MEUI_CARD_DRAG_PX     10    // a finger this far has started a drag

// Supply a square, row-major GColor8 image with transparent pixels outside
// the circle. Smaller images are centred in the same space. The sender and
// first line start at MEUI_CARD_PHOTO_TX. Later lines use the full width.
#define MEUI_CARD_PHOTO_D     41    // across, in px
#define MEUI_CARD_PHOTO_MIN   16    // the smallest drawn
#define MEUI_CARD_PHOTO_X     6     // from the card's left edge
#define MEUI_CARD_PHOTO_Y     6     // from the card's top
#define MEUI_CARD_PHOTO_GAP   6     // between it and the text
#define MEUI_CARD_PHOTO_TX    (MEUI_CARD_PHOTO_X + MEUI_CARD_PHOTO_D + MEUI_CARD_PHOTO_GAP)

// The network badge sits at the top right, level with the sender.
#define MEUI_CARD_BADGE       18    // across, in px
#define MEUI_CARD_BADGE_R     (MEUI_CARD_BADGE / 2)
#define MEUI_CARD_BADGE_X     8
#define MEUI_CARD_BADGE_Y     6     // from the card's top
#define MEUI_CARD_BADGE_GAP   5

// A quick swipe must pass the distance threshold within the time limit.
// A slow drag must cover half the height or a third of the width.
#define MEUI_CARD_SWIPE_MIN_PX  MEUI_MT_SWIPE_MIN_PX
#define MEUI_CARD_SWIPE_MAX_MS  MEUI_MT_SWIPE_MAX_MS

// MeuiCard.phase.
enum { MEUI_CARD_HIDDEN = 0,  // nothing on screen
       MEUI_CARD_IN,          // sliding up
       MEUI_CARD_UP,          // at rest (until BACK, a swipe or a shake)
       MEUI_CARD_DRAG,        // a finger on it
       MEUI_CARD_BACK,        // springing back after a short drag
       MEUI_CARD_OUT };       // leaving (MeuiCard.dir), then HIDDEN
// Direction of the exit animation.
enum { MEUI_CARD_DOWN = 0, MEUI_CARD_LEFT, MEUI_CARD_RIGHT };
// Touch and animation events. MeuiCard.why records the reason for exit.
enum { MEUI_CARD_EV_NONE = 0,
       MEUI_CARD_EV_OPEN,      // Request to open the message
       MEUI_CARD_EV_DISMISS,   // Dismissal by gesture or button
       MEUI_CARD_EV_TIMEOUT,   // Music timeout
       MEUI_CARD_EV_GONE,      // Exit complete. Check MeuiCard.why.
       MEUI_CARD_EV_OLDER,     // Swipe right for an earlier message
       MEUI_CARD_EV_NEWER,     // Swipe left for a later message
       MEUI_CARD_EV_TAP,       // Music tap. Call meui_card_key_at().
       MEUI_CARD_EV_SET_NEXT,  // Next music control set
       MEUI_CARD_EV_SET_PREV }; // Previous music control set

// Set MEUI_CARD_PAGE_ON together with the available directions in MeuiCard.page.
enum { MEUI_CARD_PAGE_ON = 1, MEUI_CARD_PAGE_OLDER = 2, MEUI_CARD_PAGE_NEWER = 4 };

// Music cards

// Use sender for the track title and text for the artist. After a change
// to the layout flags, call meui_card_fit() to recompute the height.
// Use meui_card_hold() to set the timeout after showing a track or handling
// a key press. The host supplies the player state and performs the action.
enum { MEUI_CARD_KIND_MESSAGE = 0, MEUI_CARD_KIND_MUSIC = 1 };
// MeuiCard.music flags. MEUI_MUSIC_STAY keeps the card available while
// paging through messages and enables the same shake gesture.
enum { MEUI_MUSIC_PLAYING = 1, MEUI_MUSIC_CAN_PREV = 2, MEUI_MUSIC_CAN_NEXT = 4,
       MEUI_MUSIC_NOTHING = 8, MEUI_MUSIC_OPEN = 16, MEUI_MUSIC_STAY = 32,
       MEUI_MUSIC_ROW = 64 };   // One row of controls
// Use meui_card_key_at() for hit testing. Set MeuiCard.key to highlight a key.
enum { MEUI_MUSIC_KEY_NONE = 0, MEUI_MUSIC_KEY_PREV, MEUI_MUSIC_KEY_PLAY, MEUI_MUSIC_KEY_NEXT,
       MEUI_MUSIC_KEY_VOL_DOWN, MEUI_MUSIC_KEY_VOL_UP,   // Volume keys
       MEUI_MUSIC_KEY_SEEK };                           // Seek bar
// Keep the last line inside the chord 31 px above the bottom of the dial.
// Use identical margins when fitting, painting, seeking and testing keys.
#ifdef PBL_PLATFORM_GABBRO
#define MEUI_CARD_CHIN 31
#define MEUI_CARD_INSET 44
#else
#define MEUI_CARD_CHIN 0
#define MEUI_CARD_INSET 0
#endif
#define MEUI_CARD_MUSIC_H       (55 + MEUI_CARD_CHIN)
#define MEUI_CARD_MUSIC_OPEN_H  (96 + MEUI_CARD_CHIN)
#define MEUI_CARD_MUSIC_KEYS_Y  54   // Key offset from the top
#define MEUI_CARD_MUSIC_KEY_H   36
#define MEUI_CARD_MUSIC_POP_MS  6000 // Track notification
#define MEUI_CARD_MUSIC_OPEN_MS 8000 // After the last key press
#define MEUI_CARD_MUSIC_IDLE_MS 3000 // Idle player

// During a pull from the bottom edge, pass the visible height to
// meui_card_pull(). A negative height signals release. This threshold
// opens the standard layout. The single row uses its own midpoint.
#define MEUI_CARD_MUSIC_PULL_OPEN 72

// The host prepares row-major GColor8 artwork and keeps the buffers alive
// through the last draw. Clear pixels reveal the card background.
// SMALL places a square in the photo slot. BIG fades into black from the
// left. FULL fills the background. BLUR adds a grid of darkened blocks
// behind the square. Prepare fades and darkening before drawing.
// BIG and FULL can use half-resolution buffers. At 200 px screen width,
// 48 x 48 and 100 x 48 expand to 96 x 96 and 200 x 96 respectively.
enum { MEUI_ART_NONE = 0, MEUI_ART_SMALL, MEUI_ART_BIG, MEUI_ART_FULL, MEUI_ART_BLUR };
#define MEUI_ART_CELL   5    // BLUR's block, px
#define MEUI_ART_HALF_H  48  // Maximum source height for 2x expansion
#define MEUI_ART_BIG_TX 46   // Text inset over BIG artwork

// In the standard layout, TIME and VOL add rows for playback progress and
// volume. Set ON_TIME or ON_VOL to highlight the active controls. SCRUB
// uses pos_s as the seek preview. Leave dur_s at zero for unknown duration.
// Set keys_in to keep the controls clear of a sidebar on the right.
// Known player IDs supply the badge and accent colour. Otherwise the
// badge shows the playback state.
enum { MEUI_CTL_TIME = 1, MEUI_CTL_VOL = 2, MEUI_CTL_ON_TIME = 4, MEUI_CTL_ON_VOL = 8,
       MEUI_CTL_SCRUB = 16 };
#define MEUI_CARD_MUSIC_CTL_Y   92   // First control row below the keys
#define MEUI_CARD_MUSIC_TIME_H  16   // Progress bar height
#define MEUI_CARD_MUSIC_VOL_H   12   // Volume bar height

// MEUI_MUSIC_ROW keeps the expanded card at a fixed height. The active
// control set fills one row below the track title and artist. ON_VOL shows
// the volume keys and ON_TIME shows a seek bar. Clear both flags for
// playback keys. Use meui_card_seek_s() to convert a position to seconds.

// Swipe left to request the next set. Swipe right for an earlier message
// if available, otherwise for the previous set. A short downward drag
// collapses the row. A long or quick downward swipe dismisses the card.
#define MEUI_CARD_MUSIC_ROW_H   (64 + MEUI_CARD_CHIN)
#define MEUI_CARD_MUSIC_ROW_Y   30   // Row offset from the top
#define MEUI_CARD_MUSIC_ROW_KH  26   // Key height
#define MEUI_CARD_MUSIC_ROW_X   6    // its margins, left and right (short of keys_in)
#define MEUI_CARD_MUSIC_ROW_GAP 4    // between its keys
#define MEUI_CARD_MUSIC_LINE_H  3    // the progress line along the foot

// Companion apps may send these IDs directly. Preserve existing values
// by adding new players immediately before MEUI_PLAYER_COUNT.
enum { MEUI_PLAYER_NONE = 0, MEUI_PLAYER_SPOTIFY, MEUI_PLAYER_YT_MUSIC, MEUI_PLAYER_YOUTUBE,
       MEUI_PLAYER_POCKET_CASTS, MEUI_PLAYER_AUDIBLE, MEUI_PLAYER_PANDORA, MEUI_PLAYER_AMAZON,
       MEUI_PLAYER_SOUNDCLOUD, MEUI_PLAYER_TIDAL, MEUI_PLAYER_DEEZER, MEUI_PLAYER_APPLE,
       MEUI_PLAYER_COUNT };
// Events in a single touch sequence.
enum { MEUI_CARD_TOUCH_DOWN = 0, MEUI_CARD_TOUCH_MOVE = 1, MEUI_CARD_TOUCH_UP = 2 };

typedef struct {
  // Host data. Fill before calling meui_card_put().
  int32_t  token;                         // Host message identifier
  char     sender[MEUI_CARD_SENDER_LEN];  // UTF-8, NUL-terminated
  char     text[MEUI_CARD_TEXT_LEN];      // UTF-8, NUL-terminated
  uint8_t  color;                         // GColor8 badge colour, zero for Vivid Violet

  // Animation and layout state maintained by the kit.
  uint8_t  count;     // messages shown since it came up (1 = just this one)
  uint8_t  phase;     // MEUI_CARD_*
  uint8_t  dir;       // the way out, MEUI_CARD_DOWN / LEFT / RIGHT
  uint8_t  why;       // the MEUI_CARD_EV_* that sent it out
  uint8_t  axis;      // 0 undecided, 1 horizontal, 2 vertical
  int16_t  h;         // Measured card height in pixels
  int16_t  dx, dy;    // offset from rest now (dragged, springing, leaving)
  int16_t  fx, fy;    // where BACK or OUT started from
  int16_t  tx0, ty0;  // the finger at touchdown
  uint16_t fit_width; // last measured message width, in the gap before t0
  uint32_t t0;        // Phase start time, including any entry delay
  uint32_t until;     // Shake eligibility or music timeout deadline
  // Host delay in milliseconds before entry. meui_card_put() consumes it.
  uint16_t wait;
  // Gesture state for expanding or collapsing the music card.
  uint8_t  grow;
  // Right inset in pixels for both drawing and hit testing the music controls.
  uint8_t  keys_in;
  // Optional sender photo. Copy it before meui_card_put() and release it
  // with meui_card_photo_set(c, NULL, 0) when the host finishes using it.
  uint8_t *photo;
  uint8_t  photo_d;
  // Byte offset of the first line break beside a photo, computed during fit.
  uint8_t  brk;
  // Index into MEUI_CARD_FONT, computed during fit.
  uint8_t  font;
  // Keep the page flags current. Zero allows sideways dismissal of messages.
  uint8_t  page;
  // Card kind, playback flags and highlighted key.
  uint8_t  kind;
  uint8_t  music;
  uint8_t  key;
  // Optional host-owned artwork. BLUR also uses a blk_w by blk_h grid
  // of background colours.
  uint8_t  art_style;
  uint8_t  art_w, art_h, blk_w, blk_h;
  uint8_t *art;
  uint8_t *blocks;
  // Control flags, player ID, volume range and playback times in seconds.
  uint8_t  ctl;
  uint8_t  player;
  uint8_t  vol, vol_max;
  uint16_t pos_s, dur_s;
} MeuiCard;

// A zero-initialized style gives a white background with black text.
// The service colour comes from MeuiCard.color and applies to the badge.
typedef struct {
  GColor bg;      // Background
  GColor ink;     // Text and badge outline. Clear selects automatic contrast.
  GColor rule;    // Outer shadow and separator between cards
  GColor box_ink; // Reserved for compatibility
} MeuiCardStyle;

// Validate the dimensions and byte count before copying a sender photo.
static inline bool meui_card_photo_ok(int d, int len) {
  return d >= MEUI_CARD_PHOTO_MIN && d <= MEUI_CARD_PHOTO_D && len == d * d;
}
// Pass validated pixels or NULL to free the buffer. The card owns the
// copy and reuses it for the same dimensions. On allocation failure,
// the message still displays without a photo.
static inline void meui_card_photo_set(MeuiCard *c, const uint8_t *px, int d) {
  int n = px ? d * d : 0;
  if (c->photo && (!n || c->photo_d != d)) { free(c->photo); c->photo = NULL; }
  c->photo_d = 0;
  if (!n) return;
  if (!c->photo) c->photo = (uint8_t *)malloc(n);
  if (!c->photo) return;
  memcpy(c->photo, px, n);
  c->photo_d = (uint8_t)d;
}

// The card is on screen (sliding, at rest, dragged or leaving).
static inline bool meui_card_visible(const MeuiCard *c) {
  return c->phase != MEUI_CARD_HIDDEN;
}

// Visible height for a host that moves content while the card slides.
static inline int16_t meui_card_cover_px(const MeuiCard *c, int width) {
  if (!meui_card_visible(c) || c->dy >= c->h) return 0;
  int depth = c->h - c->dy;
  int edges = c->count > 1 ? c->count - 1 : 0;
  depth += (edges > MEUI_CARD_EDGES ? MEUI_CARD_EDGES : edges) * MEUI_CARD_EDGE;
  int side = c->dx < 0 ? -c->dx : c->dx;
  int clear = width / 2 + 18;  // half the screen plus the marker radius and stroke
  if (side >= width) return 0;
  return side > clear ? depth * (width - side) / (width - clear) : depth;
}
// The single row has a fixed height. The standard layout grows with each control.
static inline int meui_card_music_open_h(const MeuiCard *c) {
  if (c->music & MEUI_MUSIC_ROW) return MEUI_CARD_MUSIC_ROW_H;
  return MEUI_CARD_MUSIC_OPEN_H + ((c->ctl & MEUI_CTL_TIME) ? MEUI_CARD_MUSIC_TIME_H : 0) +
         ((c->ctl & MEUI_CTL_VOL) ? MEUI_CARD_MUSIC_VOL_H : 0);
}
// Hit-test an expanded music card in screen coordinates. Pass the screen
// width and the y coordinate of the bottom edge. The right inset is
// reserved for the host. A miss returns MEUI_MUSIC_KEY_NONE.
static inline int meui_card_key_at(const MeuiCard *c, int x, int y, int w, int screen_h) {
  x -= MEUI_CARD_INSET;
  w -= 2 * MEUI_CARD_INSET;
  if (x < c->dx || x >= c->dx + w) return MEUI_MUSIC_KEY_NONE;
  if (c->kind != MEUI_CARD_KIND_MUSIC || !(c->music & MEUI_MUSIC_OPEN)) return MEUI_MUSIC_KEY_NONE;
  if (c->music & MEUI_MUSIC_ROW) {
    int ry = screen_h - c->h + c->dy + MEUI_CARD_MUSIC_ROW_Y;
    if (y < ry - 4 || y >= ry + MEUI_CARD_MUSIC_ROW_KH + 4) return MEUI_MUSIC_KEY_NONE;
    int rx = x - c->dx - MEUI_CARD_MUSIC_ROW_X, rw = w - c->keys_in - 2 * MEUI_CARD_MUSIC_ROW_X;
    if (rx >= rw + MEUI_CARD_MUSIC_ROW_X || rw <= 0) return MEUI_MUSIC_KEY_NONE;   // Outside the controls
    if (c->ctl & MEUI_CTL_ON_TIME) return MEUI_MUSIC_KEY_SEEK;
    if (c->ctl & MEUI_CTL_ON_VOL)
      return rx < MEUI_CARD_MUSIC_ROW_KH + MEUI_CARD_MUSIC_ROW_GAP ? MEUI_MUSIC_KEY_VOL_DOWN
           : rx >= rw - MEUI_CARD_MUSIC_ROW_KH - MEUI_CARD_MUSIC_ROW_GAP ? MEUI_MUSIC_KEY_VOL_UP
           : MEUI_MUSIC_KEY_NONE;
    int k = rx * 3 / rw;
    return k < 0 ? MEUI_MUSIC_KEY_PREV : k > 2 ? MEUI_MUSIC_KEY_NEXT : MEUI_MUSIC_KEY_PREV + k;
  }
  int top = screen_h - c->h + c->dy + MEUI_CARD_MUSIC_KEYS_Y;
  if (y < top - 4 || y >= top + MEUI_CARD_MUSIC_KEY_H + 4) return MEUI_MUSIC_KEY_NONE;
  if (c->keys_in && x - c->dx >= w - c->keys_in) return MEUI_MUSIC_KEY_NONE;   // Inside the right inset
  int k = (x - c->dx - MEUI_CARD_MARGIN) * 3 / (w - 2 * MEUI_CARD_MARGIN - c->keys_in);
  return k < 0 ? MEUI_MUSIC_KEY_PREV : k > 2 ? MEUI_MUSIC_KEY_NEXT : MEUI_MUSIC_KEY_PREV + k;
}
// Set a music timeout in milliseconds, then reschedule meui_card_step().
static inline void meui_card_hold(MeuiCard *c, uint32_t now, uint32_t ms) {
  c->until = now + ms;
}
// Cards that stay visible accept a shake once the delay expires at rest.
// On success the host can call meui_card_leave() as it would for Back.
static inline bool meui_card_shake_ok(const MeuiCard *c, uint32_t now) {
  return (c->kind == MEUI_CARD_KIND_MESSAGE || (c->music & MEUI_MUSIC_STAY)) &&
         c->phase == MEUI_CARD_UP && (int32_t)(now - c->until) >= 0;
}
// Test the initial touch against the card and its stacked edges. If it
// hits, route the entire gesture to the card, even outside its bounds.
// This inline check also works while the drawing overlay is unloaded.
static inline bool meui_card_hit(const MeuiCard *c, int y, int screen_h) {
  if (c->phase == MEUI_CARD_HIDDEN || c->phase == MEUI_CARD_OUT) return false;
  if (c->dy >= c->h) return false;
  int more = c->count > 1 ? c->count - 1 : 0;
  int edges = more > MEUI_CARD_EDGES ? MEUI_CARD_EDGES : more;
  return y >= screen_h - c->h + (c->dy > 0 ? c->dy : 0) - edges * MEUI_CARD_EDGE;
}

#include "meui_card_overlay.h"
