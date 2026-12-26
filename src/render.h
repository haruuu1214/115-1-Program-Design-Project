/*
 * render.h - draws the board, the snakes and the status bar from a Game.
 * Drawing never changes the game.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef RENDER_H
#define RENDER_H

#include "game.h"
#include "raylib.h"

/* Where the board is on the screen. */
typedef struct BoardView {
    float x;
    float y;
    float cell;     /* size of one cell in pixels */
} BoardView;

BoardView render_board_view(const Map *map);
Vector2 render_cell_center(BoardView view, Pos pos);

void render_background(int level);
void render_board(const Game *game, BoardView view);
void render_hud(const Game *game);

const char *render_booster_name(Booster booster);
Color render_booster_color(Booster booster);

/* Text helpers shared with screens.c. */
void render_text_centered(const char *text, int center_x, int y, int size, Color color);

#endif
