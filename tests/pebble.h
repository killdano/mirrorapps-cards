// Minimal host for the public header. No SDK or watch required.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t GColor;
typedef struct Layer { struct Layer *parent; } Layer;
typedef struct { Layer root; } Window;
static Window *top;
static inline Window *window_stack_get_top_window(void) { return top; }
static inline Layer *window_get_root_layer(Window *w) { return &w->root; }
static inline void layer_remove_from_parent(Layer *l) { l->parent = NULL; }
static inline void layer_add_child(Layer *p, Layer *l) { l->parent = p; }
