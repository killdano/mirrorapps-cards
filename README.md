# MirrorApps cards

Shared by MirrorMap, MirrorMov and MirrorMsg. The source came from the UI kit in MirrorMap-engine. Place this checkout at the root of each app as `.cards/`. Keep the header and implementation on the same revision.

Include `meui_card.h` for types and inline helpers. In a screen overlay define `MM_OVERLAY`, then include `meui_card.c` once. All routines are static. There is no engine dependency. Map apps include both through their existing UI kit. Define `MEUI_CARD_COMPACT` for the 96 px music keypad and Big (C) art only. Leave it unset for the full set of music layouts.

The host owns a zeroed MeuiCard, the layer, timer and input callbacks. Fill the strings, kind, optional pixels and paging bits, call meui_card_put and schedule meui_card_step at its returned delays. Draw from the layer with meui_card_draw. Forward touches beginning inside meui_card_hit to meui_card_touch. Handle OPEN, OLDER, NEWER, TAP and GONE in the host. Use meui_card_leave for Back, or after meui_card_shake_ok. Keep callbacks resident and pixels alive through the last draw.

The wire protocol, routing, storage, player source and actions belong to each app.
