/*
 * snake.h - a snake stored as a doubly linked list of segments.
 *
 * Moving one step adds a new head and removes the tail. Growing simply means
 * "do not remove the tail this time". Used by both the player and the rival.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef SNAKE_H
#define SNAKE_H

#include "map.h"

typedef struct Segment {
    Pos pos;
    struct Segment *prev;   /* towards the head */
    struct Segment *next;   /* towards the tail */
} Segment;

typedef struct Snake {
    Segment *head;
    Segment *tail;
    int length;
    int pending_growth;     /* segments still to be added, one per step */
    Direction dir;
    Pos last_tail;          /* where the tail was one step ago (for drawing) */
} Snake;

/* Creates a straight snake; the body extends behind the head. */
Snake *snake_create(Pos head, Direction dir, int length);
void snake_destroy(Snake *snake);

/* Moves the head to `next`. Returns false if memory runs out. */
bool snake_advance(Snake *snake, Pos next);

/* Removes up to `count` tail segments but keeps at least `min_length`. */
void snake_shrink(Snake *snake, int count, int min_length);

bool snake_occupies(const Snake *snake, Pos pos);

/* Would the snake bite itself at `next`? The tail cell is safe if the tail is
 * about to move away. */
bool snake_would_bite_itself(const Snake *snake, Pos next);

#endif
