/*
 * map.c - see map.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "map.h"

#include <stdlib.h>

/* ---- Positions and directions ------------------------------------------ */

bool pos_equal(Pos a, Pos b) { return a.x == b.x && a.y == b.y; }

int pos_distance(Pos a, Pos b) { return abs(a.x - b.x) + abs(a.y - b.y); }

Pos pos_move(Pos from, Direction dir)
{
    switch (dir) {
    case DIR_UP:    from.y--; break;
    case DIR_DOWN:  from.y++; break;
    case DIR_LEFT:  from.x--; break;
    case DIR_RIGHT: from.x++; break;
    default: break;
    }
    return from;
}

Direction direction_opposite(Direction dir)
{
    switch (dir) {
    case DIR_UP:   return DIR_DOWN;
    case DIR_DOWN: return DIR_UP;
    case DIR_LEFT: return DIR_RIGHT;
    default:       return DIR_LEFT;
    }
}

/* ---- Life cycle ---------------------------------------------------------- */

Map *map_create(int width, int height)
{
    Map *map = malloc(sizeof *map);
    if (map == NULL) return NULL;
    map->width = width;
    map->height = height;

    /* calloc() leaves every row pointer NULL, so map_destroy() can safely
     * clean up even if one of the row allocations below fails. */
    map->cells = calloc((size_t)height, sizeof *map->cells);
    if (map->cells == NULL) {
        free(map);
        return NULL;
    }
    for (int y = 0; y < height; y++) {
        map->cells[y] = malloc((size_t)width * sizeof **map->cells);
        if (map->cells[y] == NULL) {
            map_destroy(map);
            return NULL;
        }
    }
    map_clear(map);
    return map;
}

void map_destroy(Map *map)
{
    if (map == NULL) return;
    for (int y = 0; y < map->height; y++) free(map->cells[y]);
    free(map->cells);
    free(map);
}

void map_clear(Map *map)
{
    for (int y = 0; y < map->height; y++)
        for (int x = 0; x < map->width; x++)
            map->cells[y][x] = CELL_EMPTY;
}

/* ---- Cell access ----------------------------------------------------------- */

bool map_contains(const Map *map, Pos pos)
{
    return pos.x >= 0 && pos.x < map->width && pos.y >= 0 && pos.y < map->height;
}

Cell map_get(const Map *map, Pos pos)
{
    return map_contains(map, pos) ? map->cells[pos.y][pos.x] : CELL_OBSTACLE;
}

void map_set(Map *map, Pos pos, Cell cell)
{
    if (map_contains(map, pos)) map->cells[pos.y][pos.x] = cell;
}

/* ---- Fair random placement -------------------------------------------------- */

/* Portals count as blocks too: walking into one moves you somewhere else. */
static bool is_block(const Map *map, Pos pos)
{
    Cell cell = map_get(map, pos);
    return cell == CELL_OBSTACLE || cell == CELL_PORTAL;
}

static int count_open_neighbours(const Map *map, Pos pos)
{
    int open = 0;
    for (int d = 0; d < DIR_COUNT; d++)
        if (!is_block(map, pos_move(pos, (Direction)d))) open++;
    return open;
}

/* Flood fill: how many open cells can be reached from `start`? */
static int count_reachable(const Map *map, Pos start)
{
    size_t total = (size_t)map->width * (size_t)map->height;
    bool *visited = calloc(total, sizeof *visited);
    Pos *stack = malloc(total * sizeof *stack);
    int reached = 0;

    if (visited != NULL && stack != NULL) {
        int top = 0;
        stack[top++] = start;
        visited[start.y * map->width + start.x] = true;
        while (top > 0) {
            Pos current = stack[--top];
            reached++;
            for (int d = 0; d < DIR_COUNT; d++) {
                Pos next = pos_move(current, (Direction)d);
                if (is_block(map, next)) continue;
                if (visited[next.y * map->width + next.x]) continue;
                visited[next.y * map->width + next.x] = true;
                stack[top++] = next;
            }
        }
    }
    free(stack);
    free(visited);
    return reached;
}

bool map_is_fair(const Map *map)
{
    int open_cells = 0;
    Pos start = {0, 0};

    for (int y = 0; y < map->height; y++) {
        for (int x = 0; x < map->width; x++) {
            Pos pos = {x, y};
            if (is_block(map, pos)) continue;
            if (count_open_neighbours(map, pos) < 2) return false;
            open_cells++;
            start = pos;
        }
    }
    return open_cells > 0 && count_reachable(map, start) == open_cells;
}

static bool touches_portal(const Map *map, Pos pos)
{
    for (int d = 0; d < DIR_COUNT; d++)
        if (map_get(map, pos_move(pos, (Direction)d)) == CELL_PORTAL) return true;
    return false;
}

static bool is_reserved(Pos pos, const Pos *reserved, int count)
{
    for (int i = 0; i < count; i++)
        if (pos_equal(pos, reserved[i])) return true;
    return false;
}

int map_place_blocks(Map *map, Cell cell, int count,
                     const Pos *reserved, int reserved_count, Pos *placed)
{
    int done = 0;

    /* Limited number of attempts: a small map may not have enough fair spots. */
    for (int attempt = 0; attempt < count * 20 && done < count; attempt++) {
        Pos pos = {rand() % map->width, rand() % map->height};
        if (map_get(map, pos) != CELL_EMPTY) continue;
        if (is_reserved(pos, reserved, reserved_count)) continue;
        /* A portal exit needs room on all four sides, now and later. */
        if (cell == CELL_PORTAL && count_open_neighbours(map, pos) < 4) continue;
        if (touches_portal(map, pos)) continue;

        map_set(map, pos, cell);
        if (!map_is_fair(map)) {
            map_set(map, pos, CELL_EMPTY);  /* undo and try another cell */
            continue;
        }
        if (placed != NULL) placed[done] = pos;
        done++;
    }
    return done;
}
