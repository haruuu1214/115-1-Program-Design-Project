/*
 * path.c - see path.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "path.h"

#include <stdlib.h>

static bool is_free(const Game *game, Pos pos)
{
    return map_get(game->map, pos) == CELL_EMPTY
        && !snake_occupies(game->snake, pos)
        && !snake_occupies(game->rival, pos);
}

/*
 * Breadth-first search visits cells in order of distance. For every visited
 * cell we remember the FIRST direction taken from the start, so no path has to
 * be rebuilt once the goal is found.
 */
bool path_first_step(const Game *game, Pos from, Pos goal, Direction *step)
{
    const Map *map = game->map;
    size_t total = (size_t)map->width * (size_t)map->height;
    Pos *queue = malloc(total * sizeof *queue);
    int *first = malloc(total * sizeof *first);     /* -1 = not visited */
    bool found = false;

    if (queue != NULL && first != NULL) {
        size_t read = 0, write = 0;
        for (size_t i = 0; i < total; i++) first[i] = -1;
        first[from.y * map->width + from.x] = DIR_COUNT;    /* start marker */
        queue[write++] = from;

        while (read < write && !found) {
            Pos current = queue[read++];
            int inherited = first[current.y * map->width + current.x];
            for (int d = 0; d < DIR_COUNT && !found; d++) {
                Pos next = pos_move(current, (Direction)d);
                bool is_goal = pos_equal(next, goal);
                if (!map_contains(map, next)) continue;
                if (first[next.y * map->width + next.x] != -1) continue;
                if (!is_goal && !is_free(game, next)) continue;

                int direction = (inherited == DIR_COUNT) ? d : inherited;
                first[next.y * map->width + next.x] = direction;
                queue[write++] = next;
                if (is_goal) {
                    *step = (Direction)direction;
                    found = true;
                }
            }
        }
    }
    free(first);
    free(queue);
    return found;
}

bool path_any_step(const Game *game, Pos from, Direction *step)
{
    int offset = rand() % DIR_COUNT;    /* do not always prefer "up" */
    for (int i = 0; i < DIR_COUNT; i++) {
        Direction dir = (Direction)((i + offset) % DIR_COUNT);
        if (is_free(game, pos_move(from, dir))) {
            *step = dir;
            return true;
        }
    }
    return false;
}
