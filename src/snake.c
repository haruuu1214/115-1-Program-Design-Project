/*
 * snake.c - see snake.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "snake.h"

#include <stdlib.h>

/* ---- Linked list helpers ---------------------------------------------------- */

static bool push_head(Snake *snake, Pos pos)
{
    Segment *segment = malloc(sizeof *segment);
    if (segment == NULL) return false;
    segment->pos = pos;
    segment->prev = NULL;
    segment->next = snake->head;
    if (snake->head != NULL) snake->head->prev = segment;
    else snake->tail = segment;
    snake->head = segment;
    snake->length++;
    return true;
}

static void pop_tail(Snake *snake)
{
    Segment *old = snake->tail;
    if (old == NULL) return;
    snake->last_tail = old->pos;
    snake->tail = old->prev;
    if (snake->tail != NULL) snake->tail->next = NULL;
    else snake->head = NULL;
    snake->length--;
    free(old);
}

/* ---- Public functions --------------------------------------------------------- */

Snake *snake_create(Pos head, Direction dir, int length)
{
    Snake *snake = calloc(1, sizeof *snake);
    if (snake == NULL) return NULL;
    snake->dir = dir;

    /* Walk back to the tail position, then push segments towards the head. */
    Pos pos = head;
    for (int i = 1; i < length; i++) pos = pos_move(pos, direction_opposite(dir));
    snake->last_tail = pos;
    for (int i = 0; i < length; i++) {
        if (!push_head(snake, pos)) {
            snake_destroy(snake);
            return NULL;
        }
        pos = pos_move(pos, dir);
    }
    return snake;
}

void snake_destroy(Snake *snake)
{
    if (snake == NULL) return;
    while (snake->tail != NULL) pop_tail(snake);
    free(snake);
}

bool snake_advance(Snake *snake, Pos next)
{
    if (!push_head(snake, next)) return false;
    if (snake->pending_growth > 0) {
        snake->pending_growth--;
        snake->last_tail = snake->tail->pos;    /* the tail stays in place */
    } else {
        pop_tail(snake);
    }
    return true;
}

void snake_shrink(Snake *snake, int count, int min_length)
{
    while (count-- > 0 && snake->length > min_length) pop_tail(snake);
}

bool snake_occupies(const Snake *snake, Pos pos)
{
    if (snake == NULL) return false;
    for (const Segment *s = snake->head; s != NULL; s = s->next)
        if (pos_equal(s->pos, pos)) return true;
    return false;
}

bool snake_would_bite_itself(const Snake *snake, Pos next)
{
    if (snake->pending_growth == 0 && pos_equal(snake->tail->pos, next)) return false;
    return snake_occupies(snake, next);
}
