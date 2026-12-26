# MirrorApps Cards

A Pebble watch app can show a message or music controls over its current screen.
The card handles layout, animation, drawing and gestures. The host app supplies
the content, keeps the message history and decides what a tap does.

This repository contains the watch UI. The host handles communication with the
phone, including message delivery and playback commands. Including the renderer
alone does not connect an app to MirrorMsg or Dash.

## Include the renderer

Keep [meui_card.h](meui_card.h), [meui_card.c](meui_card.c) and
[meui_card_overlay.h](meui_card_overlay.h) at the same revision. Add their directory to your include path. The header defines the
types and inline helpers that can stay resident. Include the implementation
once in the screen overlay and exclude it from standalone compilation.

```c
#include "meui_card.h"
#define MM_OVERLAY 1
#include "meui_card.c"
```

The host supplies the overlay loader. Keep the card state, timer callback and
input callbacks resident so the state survives when the overlay unloads.
Load the overlay before calling any function defined in the implementation.

## Cover the active screen

Version 1.1 adds a shared input router and layer helpers. Create one transparent
full-screen layer and keep it and your card state in the host. Call
`meui_card_overlay_attach(layer, window)` when entering an app window and again
on return, before destroying the outgoing window. No space needs to be set
aside on a menu or editor. Before presenting a new alert, check
`meui_card_overlay_ready(layer, window, priority_prompt)`. Queue the alert if
a system window or a priority prompt is in front.

Route touch events before the screen sees them. Pass a screen-relative Y
coordinate and one of the three `MEUI_CARD_TOUCH_*` values. Set `blocked` for
areas covered by hardware button labels. This example returns true when the
screen should ignore the event.

```c
static uint8_t capture;
bool route_card(MeuiCard *c, int event, int y, int height, bool blocked,
                bool temporary) {
  int route = meui_card_overlay_route(&capture, c, event, y, height, blocked);
  if (route == MEUI_OVERLAY_CARD) {
    if (event == MEUI_CARD_TOUCH_DOWN) meui_card_overlay_begin(c, temporary);
    // Send the original event and coordinates to the loaded card handler.
  }
  return route != MEUI_OVERLAY_PASS;
}
```

For a temporary message, `meui_card_overlay_begin` disables sideways paging.
On `MEUI_CARD_EV_DISMISS`, keep the message in history when
`meui_card_overlay_tucked(c)` is true. Otherwise remove it and notify the
source. Let Back hide the card before popping a screen. Reapply your paging
flags when reopening history. Music controls retain their own gestures.

Hosts with an existing compatible renderer may include just
`meui_card_overlay.h` after their card types and hit test. Each host must
connect its window, delivery and input callbacks and rebuild. The helpers
require no additional timer or persistent drawing buffer.

Run `sh tests/run.sh` to check touch routing, card geometry and shadow
coverage on both display shapes without a watch.

## Card edges and display shapes

Version 1.3 draws a six-pixel shadow along the rounded top of the stack.
One row touches the edge and the dots thin out toward the app underneath.
The dots stay fixed in screen coordinates during a swipe. Set
`MeuiCardStyle.rule` to override the default dark or light edge.
The shadow adds no height to the card or to its touch target.

On Round 2 the text and player controls sit inside the dial. Pass the
full screen width to the drawing and hit-test helpers. Hosts that move
their own content can use `meui_card_cover_px(card, width)` during animation.

For messages using MirrorMsg service codes, define `MEUI_CARD_SERVICE_BADGES`
before including `meui_card.c`. A positive message token and a recognized
service byte in `color` select the mark and sender colour. Other hosts
keep the speech bubble, even if a badge colour matches a service code.

## Keep a sliding button bar visible

With version 1.2, call `meui_card_overlay_below(layer, buttons)` once when
attaching to a window with a right-hand button layer. Keep that order while
a card leaves and when the button labels change. In the update callback
use the current frame of the button layer, including during animation.

```c
int inset = meui_card_overlay_inset(buttons, width);
meui_card_draw_inset(ctx, card, &style, 0, width, height, inset);
```

Pass the full screen width to `meui_card_put` and `meui_card_step`.
The inset renderer remeasures message text only when the available width
changes. It keeps the height and photo fixed and uses an ellipsis if the
smallest font still overflows. Pass zero when the buttons disappear.
For music, set `keys_in` to the full button width so playback targets stay
put. On touchdown, pass `x >= width - inset` as the router's `blocked`
argument to keep the hardware button labels inert.

## Show a message

Start with a zero-initialized `MeuiCard`. This example assumes the caller owns
the card and passes the screen width in pixels.

```c
void show_example(MeuiCard *card, int width) {
  card->kind = MEUI_CARD_KIND_MESSAGE;
  card->color = GColorVividVioletARGB8;
  snprintf(card->sender, sizeof card->sender, "Alex");
  snprintf(card->text, sizeof card->text, "Meet me at the west gate.");
  meui_card_put(card, width, meui_now_ms());
}
```

1. Call `meui_card_step(card, now, width, &event)` after putting the card.
   Use the same millisecond clock throughout. The return value is the delay
   until the next step. Zero means the timer can stop.
2. Mark the layer dirty after each step, including the last one. In the
   full-screen layer's update callback, draw the underlying screen first,
   then call `meui_card_draw(ctx, card, &style, 0, width, height)`. A zeroed
   `MeuiCardStyle` gives black text on white.
3. Test the initial touch with `meui_card_hit()`. If it lands on the card,
   send the whole gesture to `meui_card_music_touch()`. This wrapper handles
   both card kinds. Redraw after each event and resume stepping on release.
4. For Back, call `meui_card_leave(card, MEUI_CARD_DOWN, MEUI_CARD_EV_DISMISS, now)`
   and resume stepping. When the last frame reports `MEUI_CARD_EV_GONE`,
   check `card->why` for the reason.

Message cards stay up until dismissed. A tap returns `MEUI_CARD_EV_OPEN`.
With paging enabled, handle `MEUI_CARD_EV_OLDER` and `MEUI_CARD_EV_NEWER`
by replacing the content, updating the paging flags and calling
`meui_card_fit()`.

For a sender photo, validate the pixel buffer with `meui_card_photo_ok()`
and copy it with `meui_card_photo_set()` before showing the card. Release
the copy with `meui_card_photo_set(card, NULL, 0)` when finished.

## Music controls

Set `kind` to `MEUI_CARD_KIND_MUSIC`. Use `sender` for the track title and
`text` for the artist. Set playback flags before measuring the card. Keep
album art buffers alive through the last draw. On `MEUI_CARD_EV_TAP`, use
`meui_card_key_at()` to identify the control and send the command through
your player integration.

Choose one build configuration before including `meui_card.c`.

| Configuration | Expanded layout |
| --- | --- |
| Default | Standard playback keys with optional progress and volume rows, or a single row selected at runtime |
| `MEUI_CARD_COMPACT` | 96 px playback keypad with optional `MEUI_ART_BIG` artwork. Leave `ctl` and `MEUI_MUSIC_ROW` clear. |
| `MEUI_CARD_ROW_ONLY` | One 64 px card with switchable playback, volume and seek controls. Set `MEUI_MUSIC_ROW` for every music card. |
