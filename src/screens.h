/*
 * screens.h - menus and message boxes. Each function draws one screen, reads
 * its keys and buttons, and returns what the player decided.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef SCREENS_H
#define SCREENS_H

#include "game.h"
#include "input.h"
#include "leaderboard.h"

typedef enum ScreenAction {
    ACTION_NONE,
    ACTION_CLICK,       /* something changed on the screen; only plays a sound */
    ACTION_START,
    ACTION_CONTINUE,
    ACTION_NEW_GAME,
    ACTION_QUIT,
    ACTION_LEADERBOARD,
    ACTION_BACK
} ScreenAction;

/* The two number fields on the first screen. */
typedef struct SetupForm {
    int values[2];      /* 0 = width, 1 = length */
    int focus;          /* the field that receives typed digits */
    bool typing;        /* false: the next digit replaces the old number */
} SetupForm;

SetupForm screens_new_form(void);
bool screens_form_is_valid(const SetupForm *form);

ScreenAction screens_setup(SetupForm *form, const KeyList *keys);
ScreenAction screens_level_clear(const Game *game, const KeyList *keys);
ScreenAction screens_pause(const KeyList *keys);
ScreenAction screens_game_end(const Game *game, const KeyList *keys);
ScreenAction screens_leaderboard(const Leaderboard *board, int new_place, const KeyList *keys);

/* Sound button in the top right corner; true if it was clicked or M pressed. */
bool screens_sound_button(bool muted, const KeyList *keys);

void screens_goodbye(void);
void screens_waiting_hint(const Game *game);

#endif
