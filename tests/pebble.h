// Minimal host for the public header. No SDK or watch required.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t argb; } GColor;
typedef struct { struct { int16_t x, y; } origin; struct { int16_t w, h; } size; } GRect;
typedef struct Layer { struct Layer *parent, *above; GRect frame; bool hidden; } Layer;
typedef struct { Layer root; } Window;
static Window *top;
static inline Window *window_stack_get_top_window(void) { return top; }
static inline Layer *window_get_root_layer(Window *w) { return &w->root; }
static inline void layer_remove_from_parent(Layer *l) { l->parent = l->above = NULL; }
static inline void layer_add_child(Layer *p, Layer *l) { l->parent = p; }
static inline void layer_insert_below_sibling(Layer *l, Layer *s) { l->parent = s->parent; l->above = s; }
static inline GRect layer_get_frame(Layer *l) { return l->frame; }
static inline bool layer_get_hidden(Layer *l) { return l->hidden; }
