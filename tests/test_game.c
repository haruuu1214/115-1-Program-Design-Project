/*
 * test_game.c - automatic tests for the game rules (no window needed).
 * Run with "mingw32-make test".
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "../src/game.h"
#include "../src/path.h"

#include <stdio.h>
#include <stdlib.h>

#define CHECK(condition)                                                    \
    do {                                                                    \
        if (!(condition)) {                                                 \
            printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition);   \
            exit(1);                                                        \
        }                                                                   \
    } while (0)

/* A game without random things in the way. */
static Game *empty_game(int width, int height)
{
    Game *game = game_create(width, height);
    CHECK(game != NULL);
    map_clear(game->map);
    game->apple = (Pos){0, 0};
    map_set(game->map, game->apple, CELL_APPLE);
    return game;
}

static void step(Game *game)
{
    game_update(game, game_step_time(game) + 0.0001f);
}

static bool saw_event(const Game *game, EventType type)
{
    for (int i = 0; i < game->event_count; i++)
        if (game->events[i].type == type) return true;
    return false;
}

static void test_map_sizes(void)
{
    CHECK(game_create(4, 10) == NULL);
    CHECK(game_create(10, 4) == NULL);
    CHECK(game_create(MAP_MAX_WIDTH + 1, 10) == NULL);
    for (int w = MAP_MIN_SIZE; w <= MAP_MAX_WIDTH; w += 5) {
        for (int h = MAP_MIN_SIZE; h <= MAP_MAX_HEIGHT; h += 5) {
            Game *game = game_create(w, h);
            CHECK(game != NULL);
            do {
                CHECK(map_is_fair(game->map));
                CHECK(game->has_apple);
                CHECK(game->portal_count == 0 || game->portal_count == 2);
                for (int p = 0; p < game->portal_count; p++)
                    for (int d = 0; d < DIR_COUNT; d++) {
                        Cell side = map_get(game->map, pos_move(game->portals[p], (Direction)d));
                        CHECK(side != CELL_OBSTACLE && side != CELL_PORTAL);
                    }
                for (Segment *s = game->snake->head; s; s = s->next)
                    CHECK(map_get(game->map, s->pos) == CELL_EMPTY);
            } while (game_next_level(game));
            CHECK(game->level == LEVEL_COUNT);
            game_destroy(game);
        }
    }
}

static void test_moving_and_growing(void)
{
    Game *game = empty_game(15, 15);
    Pos start = game->snake->head->pos;
    step(game);
    CHECK(pos_equal(game->snake->head->pos, start));    /* waits for a key */
    game_turn(game, DIR_LEFT);
    CHECK(game->waiting);                               /* no reversing */
    game_turn(game, DIR_RIGHT);
    map_set(game->map, pos_move(start, DIR_RIGHT), CELL_APPLE);
    step(game);
    CHECK(saw_event(game, EVENT_ATE_APPLE));
    CHECK(game->food_eaten == 1 && game->score == APPLE_POINTS);
    game_turn(game, DIR_UP);
    step(game);
    CHECK(game->snake->length == SNAKE_START_LENGTH + 1);
    CHECK(game->snake->dir == DIR_UP);
    game_destroy(game);
}

static void test_wall_and_extra_life(void)
{
    Game *game = empty_game(5, 5);
    game_apply_booster(game, BOOSTER_LIFE, (Pos){0, 0});
    CHECK(game->lives == START_LIVES + 1);
    game_turn(game, DIR_RIGHT);
    for (int i = 0; i < 3; i++) step(game);             /* the third hits the wall */
    CHECK(saw_event(game, EVENT_LOST_LIFE));
    CHECK(game->status == GAME_PLAYING && game->waiting && game->lives == 1);
    game_turn(game, DIR_RIGHT);
    for (int i = 0; i < 3; i++) step(game);
    CHECK(game->status == GAME_LOST);
    game_destroy(game);
}

static void test_self_collision(void)
{
    /* Four segments may chase their own tail in a square; five may not. */
    for (int length = 4; length <= 5; length++) {
        Game *game = empty_game(15, 15);
        snake_destroy(game->snake);
        game->snake = snake_create((Pos){7, 7}, DIR_RIGHT, length);
        game_turn(game, DIR_DOWN);
        step(game);
        game_turn(game, DIR_LEFT);
        step(game);
        game_turn(game, DIR_UP);
        step(game);
        CHECK(game->status == (length == 4 ? GAME_PLAYING : GAME_LOST));
        game_destroy(game);
    }
}

static void test_boosters(void)
{
    Game *game = empty_game(15, 15);
    float normal = game_step_time(game);
    game_apply_booster(game, BOOSTER_SPEED, (Pos){0, 0});
    CHECK(game_step_time(game) < normal);
    game->waiting = false;
    for (float t = 0; t < SPEED_BOOST_SECONDS + 0.1f; t += 0.05f) {
        game->step_timer = 0.0f;                        /* time passes, no steps */
        game_update(game, 0.05f);
    }
    CHECK(game_step_time(game) == normal);

    snake_destroy(game->snake);
    game->snake = snake_create((Pos){10, 7}, DIR_RIGHT, 8);
    game_apply_booster(game, BOOSTER_REDUCER, (Pos){0, 0});
    CHECK(game->snake->length == 8 - SIZE_REDUCER_SEGMENTS);
    for (int i = 0; i < 5; i++) game_apply_booster(game, BOOSTER_REDUCER, (Pos){0, 0});
    CHECK(game->snake->length == SNAKE_MIN_LENGTH);
    for (int i = 0; i < 20; i++) game_apply_booster(game, BOOSTER_LIFE, (Pos){0, 0});
    CHECK(game->lives == MAX_LIVES);
    game_destroy(game);
}

static void test_mystery_box_gives_all_types(void)
{
    int seen[BOOSTER_COUNT] = {0};
    for (int i = 0; i < 200; i++) {
        Game *game = empty_game(9, 9);
        Pos box = pos_move(game->snake->head->pos, DIR_RIGHT);
        game->mystery = (TimedItem){true, box, 10.0f};
        map_set(game->map, box, CELL_MYSTERY);
        game_turn(game, DIR_RIGHT);
        step(game);
        CHECK(saw_event(game, EVENT_GOT_BOOSTER) && !game->mystery.active);
        for (int e = 0; e < game->event_count; e++)
            if (game->events[e].type == EVENT_GOT_BOOSTER) seen[game->events[e].value]++;
        game_destroy(game);
    }
    for (int i = 0; i < BOOSTER_COUNT; i++) CHECK(seen[i] > 20);
}

static void test_portal(void)
{
    Game *game = empty_game(15, 15);
    game->portal_count = 2;
    game->portals[0] = pos_move(game->snake->head->pos, DIR_RIGHT);
    game->portals[1] = (Pos){3, 3};
    map_set(game->map, game->portals[0], CELL_PORTAL);
    map_set(game->map, game->portals[1], CELL_PORTAL);
    game_turn(game, DIR_RIGHT);
    step(game);
    CHECK(pos_equal(game->snake->head->pos, game->portals[1]));
    CHECK(saw_event(game, EVENT_TELEPORT));
    game_destroy(game);
}

/* A simple robot plays whole games to look for crashes and broken states. */
static void robot_turn(Game *game)
{
    Direction dir;
    Pos head = game->snake->head->pos;
    if ((game->mystery.active && path_first_step(game, head, game->mystery.pos, &dir))
        || (game->golden.active && path_first_step(game, head, game->golden.pos, &dir))
        || (game->has_apple && path_first_step(game, head, game->apple, &dir))
        || path_any_step(game, head, &dir)) {
        game_turn(game, dir);
        if (game->waiting) game_turn(game, DIR_RIGHT);
    } else {
        game->waiting = false;                          /* trapped: accept fate */
    }
}

static void test_robot_games(int rounds)
{
    int won = 0, lost = 0, rivals = 0, trapped = 0, boosters = 0;
    for (int round = 0; round < rounds; round++) {
        int w = MAP_MIN_SIZE + rand() % (MAP_MAX_WIDTH - MAP_MIN_SIZE + 1);
        int h = MAP_MIN_SIZE + rand() % (MAP_MAX_HEIGHT - MAP_MIN_SIZE + 1);
        if (round % 4 == 0) w = h = MAP_MIN_SIZE;
        Game *game = game_create(w, h);
        long frames = 0;
        while (game->status == GAME_PLAYING || game->status == GAME_LEVEL_CLEAR) {
            if (game->status == GAME_LEVEL_CLEAR) CHECK(game_next_level(game));
            if (game->turn_count == 0) robot_turn(game);
            game_update(game, 0.02f);
            if (saw_event(game, EVENT_RIVAL_TRAPPED)) trapped++;
            if (saw_event(game, EVENT_GOT_BOOSTER)) boosters++;
            if (game->rival != NULL) rivals++;
            CHECK(game->lives >= 0 && game->lives <= MAX_LIVES);
            CHECK(game->status == GAME_LOST || map_contains(game->map, game->snake->head->pos));
            CHECK(++frames < 2000000);
        }
        if (game->status == GAME_WON) won++;
        else lost++;
        game_destroy(game);
    }
    printf("  robot: %d won, %d lost, rival frames %d, trapped %d, boosters %d\n",
           won, lost, rivals, trapped, boosters);
    CHECK(won > 0 && rivals > 0 && boosters > 0);
}

/* Optional arguments: number of robot games, random seed. */
int main(int argc, char **argv)
{
    int rounds = argc > 1 ? atoi(argv[1]) : 400;
    srand(argc > 2 ? (unsigned int)atoi(argv[2]) : 12345u);     /* repeatable */
    test_map_sizes();
    test_moving_and_growing();
    test_wall_and_extra_life();
    test_self_collision();
    test_boosters();
    test_mystery_box_gives_all_types();
    test_portal();
    test_robot_games(rounds);
    printf("All tests passed.\n");
    return 0;
}
