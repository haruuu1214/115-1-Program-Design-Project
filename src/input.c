/*
 * input.c - see input.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "input.h"

#include "raylib.h"

KeyList input_read_keys(void)
{
    KeyList list = {.count = 0};
    for (int key = GetKeyPressed(); key != 0; key = GetKeyPressed())
        if (list.count < MAX_KEYS_PER_FRAME) list.keys[list.count++] = key;
    return list;
}

bool input_pressed(const KeyList *list, int key)
{
    for (int i = 0; i < list->count; i++)
        if (list->keys[i] == key) return true;
    return false;
}
