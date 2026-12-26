/*
 * map.h - the 2D grid: walls, food, portals and random placement.
 *
 * The grid is allocated with malloc() as an array of row pointers, so its size
 * can be chosen by the player at run time. Snakes are NOT stored in the grid;
 * they own their list of positions (see snake.h).
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

typedef struct Pos {
    int x;
    int y;
} Pos;

typedef enum Direction { DIR_UP, DIR_DOWN, DIR_LEFT, DIR_RIGHT, DIR_COUNT } Direction;

typedef enum Cell {
    CELL_EMPTY,
    CELL_OBSTACLE,
    CELL_PORTAL,
    CELL_APPLE,     /* normal food */
    CELL_GOLDEN,    /* bonus food that disappears after a while */
    CELL_MYSTERY    /* food that gives a random booster */
} Cell;

typedef struct Map {
    int width;
    int height;
    Cell **cells;   /* cells[y][x] */
} Map;

/* Small helpers for positions and directions. */
bool pos_equal(Pos a, Pos b);
int pos_distance(Pos a, Pos b);             /* steps without diagonals */
Pos pos_move(Pos from, Direction dir);
Direction direction_opposite(Direction dir);

/* Life cycle. map_create() returns NULL if memory runs out. */
Map *map_create(int width, int height);
void map_destroy(Map *map);
void map_clear(Map *map);

/* Cell access. Reading outside the map returns CELL_OBSTACLE. */
bool map_contains(const Map *map, Pos pos);
Cell map_get(const Map *map, Pos pos);
void map_set(Map *map, Pos pos, Cell cell);

/*
 * Turns up to `count` random empty cells into `cell` (an obstacle or portal),
 * never touching the `reserved` positions. A cell is only used if the map stays
 * fair (see map_is_fair). Stores the chosen positions in `placed` when it is
 * not NULL, and returns how many were placed.
 */
int map_place_blocks(Map *map, Cell cell, int count,
                     const Pos *reserved, int reserved_count, Pos *placed);

/*
 * A map is fair when all open cells are connected and none of them is a dead
 * end, so the player is never asked to reach food that cannot be left again.
 */
bool map_is_fair(const Map *map);

#endif
