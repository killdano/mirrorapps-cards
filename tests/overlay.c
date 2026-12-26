#include <assert.h>
#include "../meui_card.h"

int main(void) {
  Layer layer = {0};
  Window menu = {0}, editor = {0};
  top = &menu;
  meui_card_overlay_attach(&layer, &menu);
  assert(layer.parent == &menu.root);
  assert(meui_card_overlay_ready(&layer, &menu, false));
  assert(!meui_card_overlay_ready(&layer, &menu, true));
  assert(!meui_card_overlay_ready(&layer, &editor, false));
  top = &editor;
  meui_card_overlay_attach(&layer, &editor);
  assert(layer.parent == &editor.root);
  assert(meui_card_overlay_ready(&layer, &editor, false));

  Layer buttons = {.parent = &menu.root};
  meui_card_overlay_below(&layer, &buttons);
  assert(layer.parent == &menu.root && layer.above == &buttons);
  assert(meui_card_overlay_inset(NULL, 200) == 0);
  for (int round = 0; round <= 1; round++) {
    int width = round ? 260 : 200, bar = round ? 54 : 30;
    buttons.frame.size.w = bar;
    for (int px = -1; px <= bar + 1; px++) {
      buttons.frame.origin.x = width - px;
      assert(meui_card_overlay_inset(&buttons, width) == (px < 0 ? 0 : px > bar ? bar : px));
    }
    buttons.hidden = true;
    assert(meui_card_overlay_inset(&buttons, width) == 0);
    buttons.hidden = false;
  }

  MeuiCard card = {.phase = MEUI_CARD_UP, .h = 64, .page = MEUI_CARD_PAGE_ON};
  uint8_t capture = 0;
#define SEND(event,y,block) meui_card_overlay_route(&capture, &card, MEUI_CARD_TOUCH_##event, y, 228, block)
  assert(SEND(DOWN, 164, false) == MEUI_OVERLAY_CARD);
  assert(SEND(MOVE, 12, false) == MEUI_OVERLAY_CARD);
  assert(SEND(UP, 10, false) == MEUI_OVERLAY_CARD);
  assert(capture == MEUI_OVERLAY_PASS);
  assert(SEND(DOWN, 163, false) == MEUI_OVERLAY_PASS);
  assert(SEND(UP, 200, false) == MEUI_OVERLAY_PASS);
  assert(SEND(DOWN, 184, true) == MEUI_OVERLAY_CONSUME);
  assert(SEND(UP, 10, false) == MEUI_OVERLAY_CONSUME);
  assert(SEND(DOWN, 202, false) == MEUI_OVERLAY_CARD);
  card.phase = MEUI_CARD_OUT;
  assert(SEND(MOVE, 205, false) == MEUI_OVERLAY_CONSUME);
  card.phase = MEUI_CARD_UP;
  assert(SEND(UP, 205, false) == MEUI_OVERLAY_CONSUME);
  card.phase = MEUI_CARD_HIDDEN;
  assert(SEND(DOWN, 202, false) == MEUI_OVERLAY_PASS);
  card.phase = MEUI_CARD_UP;
  assert(SEND(UP, 202, false) == MEUI_OVERLAY_PASS);

  meui_card_overlay_begin(&card, false);
  assert(card.page == MEUI_CARD_PAGE_ON);
  meui_card_overlay_begin(&card, true);
  assert(card.page == 0);
  card.dir = MEUI_CARD_DOWN;
  assert(meui_card_overlay_tucked(&card));
  card.dir = MEUI_CARD_LEFT;
  assert(!meui_card_overlay_tucked(&card));
  card.kind = MEUI_CARD_KIND_MUSIC;
  card.page = MEUI_CARD_PAGE_ON;
  meui_card_overlay_begin(&card, true);
  assert(card.page == MEUI_CARD_PAGE_ON);
  return 0;
}
