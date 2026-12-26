// MirrorApps Cards for Pebble. Include after the renderer's MeuiCard types.
// Copyright (c) 2026 Dan McCarthy. All rights reserved.
#pragma once

// Attach the same transparent, full-screen layer above the app's content.
// Call when changing windows, never once per frame. The host retains ownership.
static inline void meui_card_overlay_attach(Layer *layer, Window *window) {
  if (!layer || !window) return;
  layer_remove_from_parent(layer);
  layer_add_child(window_get_root_layer(window), layer);
}

// Keep physical button hints above the card, including its last frame on
// dismissal. Use this when restoring the card from a different window too.
static inline void meui_card_overlay_below(Layer *layer, Layer *buttons) {
  if (!layer || !buttons) return;
  layer_remove_from_parent(layer);
  layer_insert_below_sibling(layer, buttons);
}

// The visible part of a right-hand button layer, in screen coordinates.
// Use the current frame for both layout and touchdown, even mid-slide.
static inline int meui_card_overlay_inset(Layer *buttons, int width) {
  if (!buttons || layer_get_hidden(buttons)) return 0;
  GRect b = layer_get_frame(buttons);
  int visible = width - b.origin.x;
  if (visible <= 0) return 0;
  return visible < b.size.w ? visible : b.size.w;
}

// The host supplies its active app window. Another window (e.g. system
// dictation) or a priority prompt defers delivery to the host's queue.
static inline bool meui_card_overlay_ready(Layer *layer, Window *window, bool priority) {
  return layer && window && !priority && window_stack_get_top_window() == window;
}

enum { MEUI_OVERLAY_PASS, MEUI_OVERLAY_CARD, MEUI_OVERLAY_CONSUME };

// Zero-initialize one byte per host. Decide once on touchdown, before any
// screen handles the event. Never give a stray move or lift to the screen
// after an alert disappears or the finger crosses the card's top edge.
static inline int meui_card_overlay_route(uint8_t *capture, const MeuiCard *card,
                                           int event, int y, int height, bool blocked) {
  if (event == MEUI_CARD_TOUCH_DOWN) {
    *capture = blocked ? MEUI_OVERLAY_CONSUME :
        meui_card_hit(card, y, height) ? MEUI_OVERLAY_CARD : MEUI_OVERLAY_PASS;
  }
  if (*capture == MEUI_OVERLAY_CARD &&
      (card->phase == MEUI_CARD_HIDDEN || card->phase == MEUI_CARD_OUT))
    *capture = MEUI_OVERLAY_CONSUME;
  int route = *capture;
  if (event == MEUI_CARD_TOUCH_UP) *capture = MEUI_OVERLAY_PASS;
  return route;
}

// Temporary message overlays dismiss sideways and tuck away downwards.
// Keep the host's paging policy for the full drawer and the player's controls.
static inline void meui_card_overlay_begin(MeuiCard *card, bool temporary) {
  if (temporary && card->kind == MEUI_CARD_KIND_MESSAGE) card->page = 0;
}
static inline bool meui_card_overlay_tucked(const MeuiCard *card) {
  return card->kind == MEUI_CARD_KIND_MESSAGE && card->dir == MEUI_CARD_DOWN;
}
