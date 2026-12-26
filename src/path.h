/*
 * path.h - shortest path search (breadth-first search) for the rival snake.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef PATH_H
#define PATH_H

#include "game.h"

/*
 * Finds the first step of a shortest path from `from` to `goal` around blocks,
 * snakes and all other food. Returns false if there is no path.
 */
bool path_first_step(const Game *game, Pos from, Pos goal, Direction *step);

/* Finds any direction that is safe for one step. Returns false if trapped. */
bool path_any_step(const Game *game, Pos from, Direction *step);

#endif
