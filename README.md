# MirrorApps Cards

A Pebble watch app can show a message or music controls over its current screen.
The card handles layout, animation, drawing and gestures. The host app supplies
the content, keeps the message history and decides what a tap does.

This repository contains the watch UI. The host handles communication with the
phone, including message delivery and playback commands. Including the renderer
alone does not connect an app to MirrorMsg or Dash.

## Include the renderer

Keep [meui_card.h](meui_card.h) and [meui_card.c](meui_card.c) at the same
revision. Add their directory to your include path. The header defines the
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
