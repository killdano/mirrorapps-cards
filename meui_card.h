// MirrorApps shared card kit. Extracted from MirrorMap-engine's UI kit.
// Copyright (c) 2026 Dan McCarthy. All rights reserved.
#pragma once
#include <pebble.h>
#define MEUI_CARDS_VERSION "1.0.0"
#define MEUI_HAS_CARD 1                   // the message card (2.5.0+)
#define MEUI_HAS_CARD_COLOR 1             // the card in its network's colour (2.7.0+)
#define MEUI_HAS_CARD_BAR 1               // the card in the bottom bar's shape, MeuiCard.wait (2.8.0+)
#define MEUI_HAS_CARD_PHOTO 1             // the sender's photo on the card, MeuiCard.photo (2.9.0+)
#define MEUI_HAS_CARD_BADGE 1             // the bar's colours (MeuiCardStyle.bg / ink), the network badge (2.10.0+)
#define MEUI_HAS_CARD_SHAKE 1             // the card stays up; meui_card_shake_ok (2.11.0+)
#define MEUI_HAS_CARD_FONTS 1             // the message sized to fit, MeuiCard.font (2.12.0+)
#define MEUI_HAS_CARD_PAGES 1             // sideways swipes page through earlier cards, MeuiCard.page (2.13.0+)
#define MEUI_HAS_CARD_MUSIC 1             // the music card, MeuiCard.kind / .music / .key (2.14.0+)
#define MEUI_HAS_CARD_ART 1               // the music card's album art, MeuiCard.art_* (2.16.0+)
#define MEUI_HAS_CARD_ART_HALF 1          // BIG / FULL art at half size, in 2x2 blocks (2.17.0+)
#define MEUI_HAS_CARD_PULL 1              // the music card's pull and grow (meui_card_pull,
                                          // meui_card_music_touch, meui_card_regrow),
                                          // MeuiCard.grow / .keys_in (2.18.0+)
#define MEUI_HAS_CARD_CTL 1               // the music card's time line, volume bar, player badge (2.19.0+)
#define MEUI_HAS_CARD_ROW 1               // MEUI_MUSIC_ROW: the one-row open card, its swipes (2.20.0+)
// Glyph ids (the apps' old icon_vcr kinds).
enum { MEUI_VCR_PLAY = 0, MEUI_VCR_STOP = 1, MEUI_VCR_PAUSE = 2 };

#define MEUI_MT_TAP_MAX_MS       300
#define MEUI_MT_SWIPE_MIN_PX     30
#define MEUI_MT_SWIPE_MAX_MS     300
// ----------------------------------------------------------------------------
// MESSAGE CARD (engine 2.5.0, MirrorMsg-watch#33). A new MirrorMsg message
// shown over the map instead of MirrorMsg taking over the watch. Since 2.8.0
// it takes the bottom bar's place, in the bar's shape (Dan's design note on
// MirrorMsg-watch#33, Nov 29):
//   - a band along the bottom edge, full width, with the bottom bar's
//     rounded top corners (radius 12) and its dithered shadow along the
//     curved top edge (6 rows, densest at the edge, the apps' bar shadow
//     colour: MeuiCardStyle.rule);
//   - the band and its text in the app's bottom-bar colours, by day or at
//     night (MeuiCardStyle.bg / .ink, 2.10.0, Dan's update of Nov 29: in
//     effect it is the bar, but taller);
//   - the network's colour (MeuiCard.color; Dan's final table,
//     MirrorMsg-watch#33; Vivid Violet when the phone sent none) on a badge
//     at the top right, level with the sender (2.10.0): an 18 px rounded
//     square with a speech bubble on it in white or black, whichever reads
//     better (meui_card_ink), and a 1 px ring in the text's colour when the
//     badge is under 2:1 against the band (meui_card_ring). From 2.7.0 to
//     2.9.0 the whole band was the network's colour;
//   - the sender in Gothic 28 bold, stopping short of the badge, the
//     message under it, both from the left edge across the full width;
//   - the message sized to fit (2.12.0, Dan's pick of Nov 30: MirrorMsg's
//     enhanced view's ladder), the first that fits: Bitham 42 on one line,
//     Bitham 30 on one line (those two for plain text only: Bitham has no
//     accents), Gothic 28 bold on up to 2 lines, else Gothic 24 bold on up
//     to 3, the last ending in an ellipsis when it runs on (MeuiCard.font).
//     Before 2.12.0: Gothic 24, at most 2 lines;
//   - only as tall as its text (55 px with one line of Gothic 24, 79 with
//     two, before 2.12.0);
//   - the sender's photo (2.9.0, Dan's design note part 2), when the phone
//     sent one: a circle on the left, 41 px across, 6 px in from the left
//     edge and centred on the sender and the first line of message; those
//     two start 6 px right of it, and the rest of the message runs the
//     full width under it (the first line's break is measured once, on
//     meui_card_put, in the size picked for it). At least 55 px tall. No
//     photo: the layout above, unchanged;
//   - more messages waiting: the cards behind it peek out above it (up to
//     2, each 4 px higher and 6 px narrower each side, in the same shape),
//     and "+N" between the sender and the badge past that;
//   - it slides up in Quick View's 7 frames of 33 ms with a small overshoot,
//     and leaves down (BACK, a swipe down, a wrist shake) or sideways (a
//     swipe left or right), following the finger while it is dragged;
//   - paging (2.13.0, Dan, Nov 30), when the app turns it on
//     (MeuiCard.page): a swipe right brings an earlier message (it comes in
//     from the left), a swipe left a later one (from the right), the app
//     putting it in on MEUI_CARD_EV_OLDER / _NEWER; nothing that way, it
//     springs back. Without it a sideways swipe sends the card away;
//   - it stays up until then (2.11.0, Dan, Nov 30: no timeout). A shake
//     counts only once it has been up MEUI_CARD_SHOW_MS (a shake before that
//     is the wrist raised to read it): meui_card_shake_ok().
// The app slides its bottom bar off the screen first and tells the card how
// long that takes (MeuiCard.wait): a fresh card waits that long, then slides
// up where the bar was. Once it has left (MEUI_CARD_EV_GONE), the app slides
// the bar back. What the app does with an open (tap, SELECT) is its own
// business.
//
// The app keeps one MeuiCard resident, copies the message into it (token,
// sender, text, colour, and the wait) and calls meui_card_put(); then it
// runs meui_card_step() from its resident timer trampoline for as long as
// that returns a delay, and draws with meui_card_draw() from its layer's
// update proc (a layer covering the whole screen: the shadow is written
// straight into the frame buffer). Touch goes to meui_card_touch() while
// the finger started on the card (meui_card_hit()). Times are the app's
// monotonic milliseconds.
// ----------------------------------------------------------------------------
#define MEUI_CARD_SENDER_LEN  33    // bytes with the NUL (the phone sends <= 32)
#define MEUI_CARD_TEXT_LEN    121   // bytes with the NUL (the phone sends <= 120)
#define MEUI_CARD_H           55    // the band with one line of message
#define MEUI_CARD_H2          79    // the same with a second line
#define MEUI_CARD_RADIUS      12    // its top corners: the bottom bar's
#define MEUI_CARD_SHADOW      6     // rows of shadow above it: the bottom bar's
#define MEUI_CARD_RULE        2     // unused since 2.8.0 (the rule along its top)
#define MEUI_CARD_MARGIN      5
#define MEUI_CARD_BOX         34    // unused since 2.8.0 (the initial's box)
#define MEUI_CARD_EDGE        4     // how far one waiting card peeks out above
#define MEUI_CARD_EDGES       2     // at most this many edges, then "+N"
#define MEUI_CARD_SHOW_MS     6000  // a shake dismisses it after this (2.11.0; it left by itself before)
#define MEUI_CARD_FRAME_MS    33    // Quick View's animation frame
#define MEUI_CARD_IN_FRAMES   7     // 231 ms in
#define MEUI_CARD_OUT_MS      165   // out, down or sideways
#define MEUI_CARD_BACK_MS     132   // a short drag springing back
#define MEUI_CARD_DRAG_PX     10    // a finger this far has started a drag
// The sender's photo (2.9.0): MirrorMsg's contact-photo format, d x d
// GColor8 pixels row by row, clear (alpha 0) outside its circle. The app
// asks the phone for MEUI_CARD_PHOTO_D; a smaller one sits centred in the
// same place. MEUI_CARD_PHOTO_Y below the card's top centres it on the
// sender and the first line of message; the two start at MEUI_CARD_PHOTO_TX.
#define MEUI_CARD_PHOTO_D     41    // across, in px
#define MEUI_CARD_PHOTO_MIN   16    // the smallest drawn
#define MEUI_CARD_PHOTO_X     6     // from the card's left edge
#define MEUI_CARD_PHOTO_Y     6     // from the card's top
#define MEUI_CARD_PHOTO_GAP   6     // between it and the text
#define MEUI_CARD_PHOTO_TX    (MEUI_CARD_PHOTO_X + MEUI_CARD_PHOTO_D + MEUI_CARD_PHOTO_GAP)
// The network badge (2.10.0): a rounded square at the card's top right,
// level with the sender (the photo's top and inset, mirrored).
#define MEUI_CARD_BADGE       18    // across, in px
#define MEUI_CARD_BADGE_R     4     // its corners
#define MEUI_CARD_BADGE_X     6     // from the card's right edge
#define MEUI_CARD_BADGE_Y     6     // from the card's top
#define MEUI_CARD_BADGE_GAP   4     // between it and the sender (or "+N")
// A swipe: the menu's thresholds (30 px in under 300 ms), or a slow drag
// past half the card (down) or a third of the width (sideways).
#define MEUI_CARD_SWIPE_MIN_PX  MEUI_MT_SWIPE_MIN_PX
#define MEUI_CARD_SWIPE_MAX_MS  MEUI_MT_SWIPE_MAX_MS

// MeuiCard.phase.
enum { MEUI_CARD_HIDDEN = 0,  // nothing on screen
       MEUI_CARD_IN,          // sliding up
       MEUI_CARD_UP,          // at rest (until BACK, a swipe or a shake)
       MEUI_CARD_DRAG,        // a finger on it
       MEUI_CARD_BACK,        // springing back after a short drag
       MEUI_CARD_OUT };       // leaving (MeuiCard.dir), then HIDDEN
// MeuiCard.dir: the way out.
enum { MEUI_CARD_DOWN = 0, MEUI_CARD_LEFT, MEUI_CARD_RIGHT };
// What happened, for the app to act on (and MeuiCard.why: why it left).
enum { MEUI_CARD_EV_NONE = 0,
       MEUI_CARD_EV_OPEN,      // tapped, or SELECT: the app opens the chat
       MEUI_CARD_EV_DISMISS,   // swiped away, or BACK
       MEUI_CARD_EV_TIMEOUT,   // its time ran out: before 2.11.0, and the music card's (2.14.0)
       MEUI_CARD_EV_GONE,      // it has left the screen (MeuiCard.why says why)
       MEUI_CARD_EV_OLDER,     // (2.13.0, paging) swiped right: put the earlier message in
       MEUI_CARD_EV_NEWER,     // (2.13.0, paging) swiped left: put the later one in
       MEUI_CARD_EV_TAP,       // (2.14.0, the music card) a tap: it stays; the app asks
                               //   meui_card_key_at() what was under it
       MEUI_CARD_EV_SET_NEXT,  // (2.20.0, MEUI_MUSIC_ROW) swiped left, toward the future: it
                               //   springs back; the app moves its keys to the next set
       MEUI_CARD_EV_SET_PREV };//   swiped right with no earlier message: the set before
// MeuiCard.page (2.13.0): paging on, and which ways there's a message to go to.
enum { MEUI_CARD_PAGE_ON = 1, MEUI_CARD_PAGE_OLDER = 2, MEUI_CARD_PAGE_NEWER = 4 };

// ----------------------------------------------------------------------------
// THE MUSIC CARD (2.14.0, MirrorMap#98/#99). The same card, kind
// MEUI_CARD_KIND_MUSIC: the song where the sender goes (MeuiCard.sender), the
// artist on the line under it (MeuiCard.text), and a play or pause sign in the
// badge. Open (MEUI_MUSIC_OPEN), it grows to MEUI_CARD_MUSIC_OPEN_H with three
// keys under the artist: previous, play/pause, next. It leaves by itself at
// MeuiCard.until (a message card stays): the app sets that with
// meui_card_hold() after each put and press. A tap doesn't send it away: it
// answers MEUI_CARD_EV_TAP and the app asks meui_card_key_at(). The app keeps
// the music's state and puts it in the card (refit with meui_card_fit) when it
// shows it; a message put in replaces it (kind back to message).
// ----------------------------------------------------------------------------
enum { MEUI_CARD_KIND_MESSAGE = 0, MEUI_CARD_KIND_MUSIC = 1 };
// MeuiCard.music: the music's state, and whether the card is open.
// MEUI_MUSIC_STAY: it is one of the cards being paged through (the app puts
// it in the message cards' ring): it stays, as a message does, and a shake
// can send it away.
enum { MEUI_MUSIC_PLAYING = 1, MEUI_MUSIC_CAN_PREV = 2, MEUI_MUSIC_CAN_NEXT = 4,
       MEUI_MUSIC_NOTHING = 8, MEUI_MUSIC_OPEN = 16, MEUI_MUSIC_STAY = 32,
       MEUI_MUSIC_ROW = 64 };   // (2.20.0) the app's: the one-row open card (THE ONE ROW, below)
// Its keys (MeuiCard.key: the one lit while pressed; meui_card_key_at()).
enum { MEUI_MUSIC_KEY_NONE = 0, MEUI_MUSIC_KEY_PREV, MEUI_MUSIC_KEY_PLAY, MEUI_MUSIC_KEY_NEXT,
       MEUI_MUSIC_KEY_VOL_DOWN, MEUI_MUSIC_KEY_VOL_UP,   // (2.20.0) the Volume row's - and +
       MEUI_MUSIC_KEY_SEEK };                           //   the Skip row's seek bar (drag it)
#define MEUI_CARD_MUSIC_H       55   // the pop-up: song and artist
#define MEUI_CARD_MUSIC_OPEN_H  96   // open: the keys under them
#define MEUI_CARD_MUSIC_KEYS_Y  54   // the keys' top, below the card's
#define MEUI_CARD_MUSIC_KEY_H   36
#define MEUI_CARD_MUSIC_POP_MS  6000 // the apps' times: a pop-up,
#define MEUI_CARD_MUSIC_OPEN_MS 8000 //   open, after the last press,
#define MEUI_CARD_MUSIC_IDLE_MS 3000 //   and "Nothing playing"
// Its motion (2.18.0, MirrorMov#70; MirrorMap's own copy until then,
// MirrorMap#135 and #139), in meui_card.c, THE MUSIC CARD'S MOTION:
//   meui_card_pull()         the swipe up from the bottom edge: the card
//                            under the finger, small or open by how far
//   meui_card_music_touch()  meui_card_touch(), and the small music card
//                            dragged up growing under the finger
//   meui_card_regrow()       its height changed where it stands: it springs
//                            from there to its new rest
//   meui_card_music_ms()     how long it stays from now
// What the keys and a tap do, and the phone's music, stay the app's.
// A pull let go with this many px of the card out opens it; less, small.
#define MEUI_CARD_MUSIC_PULL_OPEN 72
// The music card's album art (2.16.0, MirrorMap#98: Dan's mock-ups A, C, D
// and E). The app picks a style and puts the art in the card as GColor8
// pixels on its heap (clear, alpha 0, where the band shows through); the
// kit draws it under the text, clipped to the card's rounded top. The art
// is the phone's work: sized, faded and darkened there for its style.
//   SMALL (A)  art: a square at the photo's place; the band as it is
//   BIG (C)    art: from the card's left edge, its middle rows on a
//              shorter card, faded into black on its right; the text over it
//   FULL (D)   art: the card's background (darkened), from its left edge
//   BLUR (E)   art: the square, as SMALL, on blocks: a coarse copy of the
//              art (darkened), blk_w x blk_h cells of MEUI_ART_CELL px
// BIG, FULL and BLUR draw on black with white text.
// BIG and FULL art at most MEUI_ART_HALF_H rows tall is half size (2.17.0):
// each pixel drawn as a 2x2 block, so BIG is 48x48 and FULL 100x48 on the
// app's heap instead of 96x96 and 200x96.
enum { MEUI_ART_NONE = 0, MEUI_ART_SMALL, MEUI_ART_BIG, MEUI_ART_FULL, MEUI_ART_BLUR };
#define MEUI_ART_CELL   5    // BLUR's block, px
#define MEUI_ART_HALF_H  48  // BIG / FULL art this tall or less: 2x2 blocks (2.17.0)
#define MEUI_ART_BIG_TX 46   // BIG: the text's left edge, from the card's
// The music card's controls (2.19.0, MirrorMap#98, Dan's picks of Nov 30),
// for a phone that can work the player itself (MirrorMap Dash). The app sets
// MeuiCard.ctl (MEUI_CTL_*) and the numbers before each draw and fit; 0 is
// the card as before. Open, the card grows a row under its keys for each:
//   TIME  the time line: where the song is (pos_s) of how long it is (dur_s,
//         0 = not known), on a progress bar, the Pebble music app's red one
//   VOL   the volume bar: vol of vol_max
// ON_TIME / ON_VOL: the app's buttons are on that one (drawn in the accent
// colour, the time line with its knob). SCRUB: pos_s is where a held skip
// will land (the time in red). The rows are as wide as the keys: clear of
// MeuiCard.keys_in, the app's button bar over the card's edge (2.18.0).
// MeuiCard.player (MEUI_PLAYER_*, the phone's number for the app playing)
// puts that app's colour and a simple mark (never its logo) in the badge, in
// place of the play or pause sign, and makes its colour the card's accent
// (the lit key, the bars). 0 or a number this kit doesn't know: as before.
enum { MEUI_CTL_TIME = 1, MEUI_CTL_VOL = 2, MEUI_CTL_ON_TIME = 4, MEUI_CTL_ON_VOL = 8,
       MEUI_CTL_SCRUB = 16 };
#define MEUI_CARD_MUSIC_CTL_Y   92   // the rows' top, below the card's (under the keys)
#define MEUI_CARD_MUSIC_TIME_H  16   // the time line's row
#define MEUI_CARD_MUSIC_VOL_H   12   // the volume bar's row
// THE ONE ROW (2.20.0, MirrorMap#98, Dan's pick of Nov 30). With
// MEUI_MUSIC_ROW the open music card is MEUI_CARD_MUSIC_ROW_H tall whatever
// it shows: the song in bold and " - artist" on one line, and under it one
// row, the set the app's buttons are on (MeuiCard.ctl):
//   ON_VOL   the volume bar between - and + keys (MEUI_MUSIC_KEY_VOL_DOWN / _UP)
//   ON_TIME  the seek bar, the position and the length either side, and a
//            knob; a finger on it is MEUI_MUSIC_KEY_SEEK, meui_card_seek_s()
//            says where it is in the song
//   neither  the three keys: previous, play / pause, next
// and, in the Volume and Next sets with TIME, a thin progress line along the
// card's foot. Every row stays clear of keys_in. The SMALL / BLUR square is
// left out on it (no room beside the row). Its swipes: sideways it never
// leaves; right, with an earlier message (MEUI_CARD_PAGE_OLDER), that comes in
// (MEUI_CARD_EV_OLDER), else it springs back with MEUI_CARD_EV_SET_PREV; left
// (nothing is newer than the music) it springs back with
// MEUI_CARD_EV_SET_NEXT. Dragged down, the open card shrinks to the small one
// under the finger and settles small, unless it went far or fast enough to
// be dismissed (meui_card_music_touch). Without the bit: the 2.14.0 to 2.19.0
// card. An app that always sets it can #define MEUI_CARD_ROW_ONLY before
// including meui_card.c: its blob then goes without the older layout.
#define MEUI_CARD_MUSIC_ROW_H   64   // the open card's height
#define MEUI_CARD_MUSIC_ROW_Y   30   // the row's top, below the card's
#define MEUI_CARD_MUSIC_ROW_KH  26   // the row's height (its keys')
#define MEUI_CARD_MUSIC_ROW_X   6    // its margins, left and right (short of keys_in)
#define MEUI_CARD_MUSIC_ROW_GAP 4    // between its keys
#define MEUI_CARD_MUSIC_LINE_H  3    // the progress line along the foot
// The players. The phone sends these numbers (MirrorMap Dash's MusicPlayers
// mirrors them): append only, never renumber.
enum { MEUI_PLAYER_NONE = 0, MEUI_PLAYER_SPOTIFY, MEUI_PLAYER_YT_MUSIC, MEUI_PLAYER_YOUTUBE,
       MEUI_PLAYER_POCKET_CASTS, MEUI_PLAYER_AUDIBLE, MEUI_PLAYER_PANDORA, MEUI_PLAYER_AMAZON,
       MEUI_PLAYER_SOUNDCLOUD, MEUI_PLAYER_TIDAL, MEUI_PLAYER_DEEZER, MEUI_PLAYER_APPLE,
       MEUI_PLAYER_COUNT };
// meui_card_touch() types (the same numbers as ME_TOUCH_*).
enum { MEUI_CARD_TOUCH_DOWN = 0, MEUI_CARD_TOUCH_MOVE = 1, MEUI_CARD_TOUCH_UP = 2 };

typedef struct {
  // The newest message. The app fills these, then calls meui_card_put().
  int32_t  token;                         // the phone's id for it
  char     sender[MEUI_CARD_SENDER_LEN];  // UTF-8, NUL-terminated
  char     text[MEUI_CARD_TEXT_LEN];      // UTF-8, NUL-terminated
  uint8_t  color;                         // the network's GColor8 argb, the badge
                                          // (2.10.0; the band 2.7.0 to 2.9.0);
                                          // 0 = none sent: VividViolet
  // The kit's.
  uint8_t  count;     // messages shown since it came up (1 = just this one)
  uint8_t  phase;     // MEUI_CARD_*
  uint8_t  dir;       // the way out, MEUI_CARD_DOWN / LEFT / RIGHT
  uint8_t  why;       // the MEUI_CARD_EV_* that sent it out
  uint8_t  axis;      // a drag's axis: 0 not yet, 1 sideways, 2 down
  int16_t  h;         // band height: MEUI_CARD_H or MEUI_CARD_H2
  int16_t  dx, dy;    // offset from rest now (dragged, springing, leaving)
  int16_t  fx, fy;    // where BACK or OUT started from
  int16_t  tx0, ty0;  // the finger at touchdown
  uint32_t t0;        // the phase's start (touchdown, for DRAG; for IN,
                      // after the wait)
  uint32_t until;     // from this time a shake dismisses it (2.11.0; UP left
                      // by itself at it before)
  // The app's, set before meui_card_put() (2.8.0): ms a fresh card waits
  // before it slides up, while the app's bottom bar slides out of its way.
  // 0: at once. put() uses it up.
  uint16_t wait;
  // The kit's (2.18.0): the small music card is being dragged up, and grows
  // under the finger (meui_card_music_touch).
  uint8_t  grow;
  // The app's (2.18.0): px at the card's right that the open music card's
  // keys stay clear of, so the app's button bar can slide over the card's
  // edge and the keys stay tappable (meui_card_key_at too). 0: the keys
  // across the card, as before.
  uint8_t  keys_in;
  // The app's (2.9.0): the newest message's sender photo, photo_d x photo_d
  // (MEUI_CARD_PHOTO_*), on the app's heap. NULL / 0: none, the layout
  // without it. Set it with meui_card_photo_set() before meui_card_put();
  // the app drops it (meui_card_photo_set(c, NULL, 0)) once the card has
  // gone and nothing waits to go up with it.
  uint8_t *photo;
  uint8_t  photo_d;
  // The kit's (2.9.0): with a photo, where the first line of text (beside
  // it) ends, in bytes; the rest runs under it. Set by meui_card_put().
  uint8_t  brk;
  // The kit's (2.12.0): the message's size, an index into the size ladder
  // (meui_card.c, MEUI_CARD_FONT). Set by meui_card_put().
  uint8_t  font;
  // The app's (2.13.0): MEUI_CARD_PAGE_* bits, kept current as it pages. 0:
  // no paging, a sideways swipe sends the card away (before 2.13.0).
  uint8_t  page;
  // The app's (2.14.0): MEUI_CARD_KIND_*, and for the music card its state
  // (MEUI_MUSIC_*) and the key lit while pressed (MEUI_MUSIC_KEY_*).
  uint8_t  kind;
  uint8_t  music;
  uint8_t  key;
  // The app's (2.16.0): the music card's album art (MEUI_ART_*), on the
  // app's heap: art_w x art_h GColor8, and for BLUR blk_w x blk_h blocks.
  // NULL: none, the card as before.
  uint8_t  art_style;
  uint8_t  art_w, art_h, blk_w, blk_h;
  uint8_t *art;
  uint8_t *blocks;
  // The app's (2.19.0): the music card's controls (MEUI_CTL_*, 0: none),
  // the player (MEUI_PLAYER_*), the volume, and the time line in seconds.
  uint8_t  ctl;
  uint8_t  player;
  uint8_t  vol, vol_max;
  uint16_t pos_s, dur_s;
} MeuiCard;

// Colours. Each app passes its own day or night set: its bottom bar's.
// Since 2.10.0 the band is bg and the sender and message are ink (and the
// badge's ring, when it has one); an older caller that leaves them clear
// gets white with black text. The network's colour is the message's
// (MeuiCard.color), on the badge only. `rule` (2.8.0) is the colour of the
// shadow along its top, the app's bottom-bar shadow colour. box_ink is
// unused since 2.7.0 and stays so older callers still compile. (From 2.7.0
// to 2.9.0 bg and ink were ignored: the band was the network's colour.)
typedef struct {
  GColor bg;      // the band (since 2.10.0; ignored 2.7.0 to 2.9.0)
  GColor ink;     // the sender, the message, the badge's ring (the same)
  GColor rule;    // since 2.8.0: the shadow above it (was the rule on its top)
  GColor box_ink; // unused since 2.7.0 (was the initial on the box)
} MeuiCardStyle;

// A photo the card can show (2.9.0): d x d bytes (len), d from
// MEUI_CARD_PHOTO_MIN to MEUI_CARD_PHOTO_D.
static inline bool meui_card_photo_ok(int d, int len) {
  return d >= MEUI_CARD_PHOTO_MIN && d <= MEUI_CARD_PHOTO_D && len == d * d;
}
// The app's half of the photo (2.9.0), resident: copy px (d x d, checked
// with meui_card_photo_ok) into the card for the next meui_card_put(), or
// drop the one it holds (px NULL). The copy is on the app's heap, the same
// buffer reused while the size stays; without the heap for it the card just
// shows without a photo. Call it before the kit draws the card again.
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
// The open music card's height (2.19.0): the keys, and a row for each of
// its controls (MeuiCard.ctl).
static inline int meui_card_music_open_h(const MeuiCard *c) {
  if (c->music & MEUI_MUSIC_ROW) return MEUI_CARD_MUSIC_ROW_H;   // (2.20.0) one row, any set
  return MEUI_CARD_MUSIC_OPEN_H + ((c->ctl & MEUI_CTL_TIME) ? MEUI_CARD_MUSIC_TIME_H : 0) +
         ((c->ctl & MEUI_CTL_VOL) ? MEUI_CARD_MUSIC_VOL_H : 0);
}
// The music card's key under screen (x, y) (2.14.0), or MEUI_MUSIC_KEY_NONE:
// only while it's open. The keys share the width less the margins, in
// thirds, short of MeuiCard.keys_in (2.18.0: a touch in those px is no
// key). w: the screen's width; screen_h: where the card's foot is.
// Resident, for the app's touch router.
static inline int meui_card_key_at(const MeuiCard *c, int x, int y, int w, int screen_h) {
  if (c->kind != MEUI_CARD_KIND_MUSIC || !(c->music & MEUI_MUSIC_OPEN)) return MEUI_MUSIC_KEY_NONE;
  if (c->music & MEUI_MUSIC_ROW) {   // (2.20.0) the one row: the set's keys, or the seek bar
    int ry = screen_h - c->h + c->dy + MEUI_CARD_MUSIC_ROW_Y;
    if (y < ry - 4 || y >= ry + MEUI_CARD_MUSIC_ROW_KH + 4) return MEUI_MUSIC_KEY_NONE;
    int rx = x - c->dx - MEUI_CARD_MUSIC_ROW_X, rw = w - c->keys_in - 2 * MEUI_CARD_MUSIC_ROW_X;
    if (rx >= rw + MEUI_CARD_MUSIC_ROW_X || rw <= 0) return MEUI_MUSIC_KEY_NONE;   // the bar's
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
  if (c->keys_in && x - c->dx >= w - c->keys_in) return MEUI_MUSIC_KEY_NONE;   // the bar's (2.18.0)
  int k = (x - c->dx - MEUI_CARD_MARGIN) * 3 / (w - 2 * MEUI_CARD_MARGIN - c->keys_in);
  return k < 0 ? MEUI_MUSIC_KEY_PREV : k > 2 ? MEUI_MUSIC_KEY_NEXT : MEUI_MUSIC_KEY_PREV + k;
}
// The music card leaves by itself ms from now (2.14.0); the app then runs
// meui_card_step(). Resident.
static inline void meui_card_hold(MeuiCard *c, uint32_t now, uint32_t ms) {
  c->until = now + ms;
}
// A wrist shake now dismisses the card (2.11.0): it is at rest and has been up
// MEUI_CARD_SHOW_MS since it came up, a new message last joined it or a finger
// last let go of it. The app then sends it out as for BACK (meui_card_leave
// down, MEUI_CARD_EV_DISMISS). Resident, for the app's tap handler.
static inline bool meui_card_shake_ok(const MeuiCard *c, uint32_t now) {
  return (c->kind == MEUI_CARD_KIND_MESSAGE || (c->music & MEUI_MUSIC_STAY)) &&
         c->phase == MEUI_CARD_UP && (int32_t)(now - c->until) >= 0;
}
// A touchdown at screen y (the screen ending at screen_h) lands on the card
// or the edges stacked on it, and the card takes the gesture: the app sends
// every event up to the liftoff to meui_card_touch(), none to the map. Not
// while it is still below the screen (waiting for the bar, 2.8.0).
// Resident, so the touch router can ask without the card's code loaded.
static inline bool meui_card_hit(const MeuiCard *c, int y, int screen_h) {
  if (c->phase == MEUI_CARD_HIDDEN || c->phase == MEUI_CARD_OUT) return false;
  if (c->dy >= c->h) return false;
  int more = c->count > 1 ? c->count - 1 : 0;
  int edges = more > MEUI_CARD_EDGES ? MEUI_CARD_EDGES : more;
  return y >= screen_h - c->h + (c->dy > 0 ? c->dy : 0) - edges * MEUI_CARD_EDGE;
}
