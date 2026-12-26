/*
 * input.h - the keys that were pressed since the last frame, in order.
 *
 * raylib's IsKeyPressed() only compares the keyboard state of two frames, so a
 * very short tap between them is lost. Its key queue records every press; we
 * empty that queue once per frame and share the list with all screens.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>

#define MAX_KEYS_PER_FRAME 16

typedef struct KeyList {
    int keys[MAX_KEYS_PER_FRAME];
    int count;
} KeyList;

/* Call exactly once per frame. */
KeyList input_read_keys(void);

bool input_pressed(const KeyList *list, int key);

#endif
