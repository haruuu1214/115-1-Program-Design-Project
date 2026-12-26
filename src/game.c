/*
 * game.c - see game.h.
 *
 * Order of this file: levels, events, food, boosters, player, rival, public API.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "game.h"

#include "path.h"

#include <stdlib.h>

/* ---- Levels ------------------------------------------------------------------ */

LevelConfig level_config(int level)
{
    static const LevelConfig levels[LEVEL_COUNT] = {
        /* name             step   obstacles  portals  rival */
        {"Green Meadow",   0.190f,    2,      false,   false},
        {"Dusty Desert",   0.165f,    5,      false,   false},
        {"Frozen Cave",    0.145f,    5,      true,    false},
        {"Lava Field",     0.130f,    7,      false,   true},
        {"The Void",       0.115f,    7,      true,    true},
    };
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return levels[level - 1];
}

/* Later levels need more food, but a tiny map must not ask for too much. */
static int level_goal(const Game *game)
{
    int goal = LEVEL_BASE_GOAL + game->level;
    int limit = game->map->width * game->map->height / CELLS_PER_GOAL_FOOD;
    if (goal > limit) goal = limit;
    if (goal < LEVEL_MIN_GOAL) goal = LEVEL_MIN_GOAL;
    return goal;
}

float game_step_time(const Game *game)
{
    float time = level_config(game->level).step_time;
    return game->speed_left > 0.0f ? time * SPEED_BOOST_FACTOR : time;
}

float game_rival_step_time(const Game *game)
{
    return level_config(game->level).step_time * RIVAL_STEP_FACTOR;
}

/* Seconds needed to cross the whole map; keeps timers fair on every size. */
static float crossing_time(const Game *game)
{
    int distance = game->map->width + game->map->height;
    return (float)distance * level_config(game->level).step_time;
}

float game_item_lifetime(const Game *game) { return 4.0f + 1.2f * crossing_time(game); }

float game_combo_window(const Game *game) { return 2.0f + 0.6f * crossing_time(game); }

/* ---- Events ------------------------------------------------------------------ */

static void emit(Game *game, EventType type, Pos pos, int value)
{
    if (game->event_count >= MAX_EVENTS) return;
    game->events[game->event_count++] = (Event){type, pos, value};
}

/* ---- Food -------------------------------------------------------------------- */

static bool is_vacant(const Game *game, Pos pos)
{
    return map_get(game->map, pos) == CELL_EMPTY
        && !snake_occupies(game->snake, pos)
        && !snake_occupies(game->rival, pos);
}

/*
 * Picks a random vacant cell. Counting the vacant cells first and then walking
 * to number rand() % count always finishes, even when the map is nearly full.
 */
static bool random_vacant_cell(const Game *game, Pos *result)
{
    int vacant = 0;
    for (int y = 0; y < game->map->height; y++)
        for (int x = 0; x < game->map->width; x++)
            if (is_vacant(game, (Pos){x, y})) vacant++;
    if (vacant == 0) return false;

    int target = rand() % vacant;
    for (int y = 0; y < game->map->height; y++) {
        for (int x = 0; x < game->map->width; x++) {
            if (!is_vacant(game, (Pos){x, y})) continue;
            if (target-- == 0) {
                *result = (Pos){x, y};
                return true;
            }
        }
    }
    return false;
}

static void spawn_apple(Game *game)
{
    game->has_apple = random_vacant_cell(game, &game->apple);
    if (game->has_apple) map_set(game->map, game->apple, CELL_APPLE);
}

static void spawn_timed_item(Game *game, TimedItem *item, Cell cell)
{
    if (item->active || !random_vacant_cell(game, &item->pos)) return;
    item->active = true;
    item->time_left = game_item_lifetime(game);
    map_set(game->map, item->pos, cell);
}

static void remove_timed_item(Game *game, TimedItem *item)
{
    if (!item->active) return;
    item->active = false;
    map_set(game->map, item->pos, CELL_EMPTY);
}

static void update_timed_item(Game *game, TimedItem *item, float dt)
{
    if (!item->active) return;
    item->time_left -= dt;
    if (item->time_left <= 0.0f) remove_timed_item(game, item);
}

/* Eating quickly raises the combo, which multiplies all points. */
static int add_points(Game *game, int base)
{
    if (game->combo_left > 0.0f && game->combo < MAX_COMBO) game->combo++;
    game->combo_left = game_combo_window(game);

    int points = base * game->level * game->combo;
    if (game->speed_left > 0.0f) points *= SPEED_BOOST_SCORE_FACTOR;
    game->score += points;
    return points;
}

/* ---- Boosters ------------------------------------------------------------------ */

void game_apply_booster(Game *game, Booster booster, Pos pos)
{
    switch (booster) {
    case BOOSTER_SPEED:
        game->speed_left = SPEED_BOOST_SECONDS;
        break;
    case BOOSTER_REDUCER:
        snake_shrink(game->snake, SIZE_REDUCER_SEGMENTS, SNAKE_MIN_LENGTH);
        break;
    case BOOSTER_LIFE:
        if (game->lives < MAX_LIVES) game->lives++;
        break;
    default:
        return;
    }
    emit(game, EVENT_GOT_BOOSTER, pos, booster);
}

/* ---- Player ---------------------------------------------------------------------- */

static Pos start_position(const Map *map)
{
    return (Pos){map->width / 2, map->height / 2};
}

static Snake *create_player(const Map *map)
{
    return snake_create(start_position(map), DIR_RIGHT, SNAKE_START_LENGTH);
}

static void reset_movement(Game *game)
{
    game->waiting = true;
    game->turn_count = 0;
    game->step_timer = 0.0f;
    game->speed_left = 0.0f;
    game->combo = 1;
    game->combo_left = 0.0f;
}

static void remove_rival(Game *game)
{
    snake_destroy(game->rival);
    game->rival = NULL;
    game->rival_timer = 0.0f;
    game->rival_respawn = RIVAL_RESPAWN_SECONDS;
}

/* Food lying where the snake is about to appear has to move away. */
static void clear_food_under_snake(Game *game)
{
    if (game->golden.active && snake_occupies(game->snake, game->golden.pos))
        remove_timed_item(game, &game->golden);
    if (game->mystery.active && snake_occupies(game->snake, game->mystery.pos))
        remove_timed_item(game, &game->mystery);
    if (game->has_apple && snake_occupies(game->snake, game->apple)) {
        map_set(game->map, game->apple, CELL_EMPTY);
        spawn_apple(game);
    }
}

/*
 * After losing a life the snake restarts in the middle, short enough to be
 * safe, and grows back to its old length while it moves.
 */
static bool respawn_player(Game *game)
{
    int old_length = game->snake->length + game->snake->pending_growth;
    Snake *fresh = create_player(game->map);
    if (fresh == NULL) return false;

    snake_destroy(game->snake);
    game->snake = fresh;
    if (old_length > SNAKE_START_LENGTH)
        fresh->pending_growth = old_length - SNAKE_START_LENGTH;

    remove_rival(game);
    clear_food_under_snake(game);
    reset_movement(game);
    return true;
}

static void handle_crash(Game *game)
{
    Pos pos = game->snake->head->pos;
    game->lives--;
    if (game->lives > 0 && respawn_player(game)) {
        emit(game, EVENT_LOST_LIFE, pos, game->lives);
    } else {
        game->status = GAME_LOST;
        emit(game, EVENT_GAME_OVER, pos, 0);
    }
}

static void eat_apple(Game *game, Pos pos)
{
    emit(game, EVENT_ATE_APPLE, pos, add_points(game, APPLE_POINTS));
    spawn_apple(game);
    if (rand() % 100 < MYSTERY_CHANCE_PERCENT)
        spawn_timed_item(game, &game->mystery, CELL_MYSTERY);
    if (rand() % 100 < GOLDEN_CHANCE_PERCENT)
        spawn_timed_item(game, &game->golden, CELL_GOLDEN);
}

/* Every kind of food makes the snake one segment longer and counts as food. */
static void eat_cell(Game *game, Pos pos)
{
    Cell food = map_get(game->map, pos);
    if (food != CELL_APPLE && food != CELL_GOLDEN && food != CELL_MYSTERY) return;

    map_set(game->map, pos, CELL_EMPTY);
    game->snake->pending_growth++;
    game->food_eaten++;

    if (food == CELL_APPLE) {
        eat_apple(game, pos);
    } else if (food == CELL_GOLDEN) {
        game->golden.active = false;
        emit(game, EVENT_ATE_GOLDEN, pos, add_points(game, GOLDEN_POINTS));
    } else {
        game->mystery.active = false;
        add_points(game, MYSTERY_POINTS);
        game_apply_booster(game, (Booster)(rand() % BOOSTER_COUNT), pos);
    }

    if (game->food_eaten >= game->food_goal) {
        game->status = game->level < LEVEL_COUNT ? GAME_LEVEL_CLEAR : GAME_WON;
        emit(game, EVENT_LEVEL_CLEAR, pos, game->level);
    }
}

static void apply_next_turn(Game *game)
{
    if (game->turn_count == 0) return;
    game->snake->dir = game->turns[0];
    for (int i = 1; i < game->turn_count; i++) game->turns[i - 1] = game->turns[i];
    game->turn_count--;
}

/* If `pos` is a portal, returns the position of the other one. */
static Pos through_portal(const Game *game, Pos pos)
{
    if (game->portal_count == 2) {
        if (pos_equal(pos, game->portals[0])) return game->portals[1];
        if (pos_equal(pos, game->portals[1])) return game->portals[0];
    }
    return pos;
}

static bool is_deadly(const Game *game, Pos pos)
{
    return map_get(game->map, pos) == CELL_OBSTACLE     /* also outside the map */
        || snake_would_bite_itself(game->snake, pos)
        || snake_occupies(game->rival, pos);
}

static void step_player(Game *game)
{
    apply_next_turn(game);
    Pos ahead = pos_move(game->snake->head->pos, game->snake->dir);
    Pos next = through_portal(game, ahead);

    if (is_deadly(game, next) || !snake_advance(game->snake, next)) {
        handle_crash(game);
        return;
    }
    if (!pos_equal(ahead, next)) emit(game, EVENT_TELEPORT, next, 0);
    eat_cell(game, next);
}

/* ---- Rival ----------------------------------------------------------------------- */

static bool level_has_rival(const Game *game)
{
    return level_config(game->level).has_rival
        && game->map->width * game->map->height >= RIVAL_MIN_CELLS;
}

static void try_spawn_rival(Game *game)
{
    Pos pos;
    if (!random_vacant_cell(game, &pos)) return;
    /* Too close would be unfair; simply try again on the next update. */
    if (pos_distance(pos, game->snake->head->pos) < 6) return;
    game->rival = snake_create(pos, DIR_RIGHT, 1);
    if (game->rival != NULL) game->rival->pending_growth = RIVAL_LENGTH - 1;
    game->rival_timer = 0.0f;
}

static void step_rival(Game *game)
{
    Snake *rival = game->rival;
    Pos head = rival->head->pos;
    Direction dir;

    bool can_move = (game->has_apple && path_first_step(game, head, game->apple, &dir))
                 || path_any_step(game, head, &dir);
    if (!can_move) {
        int points = RIVAL_TRAP_POINTS * game->level;
        game->score += points;
        emit(game, EVENT_RIVAL_TRAPPED, head, points);
        remove_rival(game);
        return;
    }

    Pos next = pos_move(head, dir);
    rival->dir = dir;
    if (!snake_advance(rival, next)) return;
    if (map_get(game->map, next) == CELL_APPLE) {
        map_set(game->map, next, CELL_EMPTY);
        if (rival->length < RIVAL_MAX_LENGTH) rival->pending_growth++;
        emit(game, EVENT_RIVAL_ATE, next, 0);
        spawn_apple(game);
    }
}

static void update_rival(Game *game, float dt)
{
    if (!level_has_rival(game)) return;
    if (game->rival == NULL) {
        game->rival_respawn -= dt;
        if (game->rival_respawn <= 0.0f) try_spawn_rival(game);
        return;
    }
    game->rival_timer += dt;
    if (game->rival_timer >= game_rival_step_time(game)) {
        game->rival_timer -= game_rival_step_time(game);
        step_rival(game);
    }
}

/* ---- Building a level --------------------------------------------------------------- */

/* The start cells and the cells in front of the snake must stay clear. */
static void place_blocks(Game *game, LevelConfig config)
{
    Map *map = game->map;
    Pos start = start_position(map);
    Pos reserved[SNAKE_START_LENGTH + 2];
    for (int i = 0; i < SNAKE_START_LENGTH + 2; i++)
        reserved[i] = (Pos){start.x + 2 - i, start.y};

    game->portal_count = 0;
    if (config.has_portals) {
        game->portal_count = map_place_blocks(map, CELL_PORTAL, 2, reserved,
                                              SNAKE_START_LENGTH + 2, game->portals);
        if (game->portal_count == 1) {      /* a single portal is useless */
            map_set(map, game->portals[0], CELL_EMPTY);
            game->portal_count = 0;
        }
    }
    int obstacles = map->width * map->height * config.obstacle_percent / 100;
    map_place_blocks(map, CELL_OBSTACLE, obstacles, reserved, SNAKE_START_LENGTH + 2, NULL);
}

static bool start_level(Game *game, int level)
{
    game->level = level;
    game->status = GAME_PLAYING;
    game->food_eaten = 0;
    game->food_goal = level_goal(game);
    game->golden.active = false;
    game->mystery.active = false;
    game->event_count = 0;

    snake_destroy(game->snake);
    game->snake = create_player(game->map);
    if (game->snake == NULL) return false;
    remove_rival(game);

    map_clear(game->map);
    place_blocks(game, level_config(level));
    spawn_apple(game);
    reset_movement(game);
    return true;
}

/* ---- Public API ------------------------------------------------------------------------ */

Game *game_create(int width, int height)
{
    if (width < MAP_MIN_SIZE || height < MAP_MIN_SIZE) return NULL;
    if (width > MAP_MAX_WIDTH || height > MAP_MAX_HEIGHT) return NULL;

    Game *game = calloc(1, sizeof *game);
    if (game == NULL) return NULL;
    game->lives = START_LIVES;
    game->map = map_create(width, height);
    if (game->map == NULL || !start_level(game, 1)) {
        game_destroy(game);
        return NULL;
    }
    return game;
}

void game_destroy(Game *game)
{
    if (game == NULL) return;
    snake_destroy(game->snake);
    snake_destroy(game->rival);
    map_destroy(game->map);
    free(game);
}

bool game_next_level(Game *game)
{
    if (game->level >= LEVEL_COUNT) return false;
    return start_level(game, game->level + 1);
}

void game_turn(Game *game, Direction dir)
{
    if (game->status != GAME_PLAYING) return;

    /* Compare with the direction the snake will have when this turn is used. */
    Direction last = game->turn_count > 0 ? game->turns[game->turn_count - 1]
                                          : game->snake->dir;
    if (dir == direction_opposite(last)) return;
    if (dir == last) {
        game->waiting = false;      /* "straight on" may start the snake */
        return;
    }
    if (game->turn_count >= TURN_QUEUE_SIZE) return;
    game->turns[game->turn_count++] = dir;
    game->waiting = false;
}

static void update_timers(Game *game, float dt)
{
    if (game->speed_left > 0.0f) game->speed_left -= dt;
    if (game->combo_left > 0.0f) {
        game->combo_left -= dt;
        if (game->combo_left <= 0.0f) game->combo = 1;
    }
    update_timed_item(game, &game->golden, dt);
    update_timed_item(game, &game->mystery, dt);
}

void game_update(Game *game, float dt)
{
    game->event_count = 0;
    if (game->status != GAME_PLAYING || game->waiting) return;

    update_timers(game, dt);
    if (!game->has_apple) spawn_apple(game);    /* the map was full before */
    update_rival(game, dt);

    game->step_timer += dt;
    if (game->step_timer >= game_step_time(game)) {
        game->step_timer -= game_step_time(game);
        step_player(game);
        /* After a slow frame, never owe more than one step. */
        if (game->step_timer > game_step_time(game)) game->step_timer = 0.0f;
    }
}
