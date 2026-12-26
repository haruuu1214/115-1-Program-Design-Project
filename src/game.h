/*
 * game.h - the rules of the game. Contains no graphics, sound or keyboard code,
 * so the same rules run in the real game and in the automatic tests.
 *
 * The rest of the program:
 *   - sends turns with game_turn(),
 *   - lets time pass with game_update(),
 *   - reads the public fields to draw the game,
 *   - reads game->events to play sounds and effects.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef GAME_H
#define GAME_H

#include "config.h"
#include "map.h"
#include "snake.h"

typedef enum GameStatus {
    GAME_PLAYING,
    GAME_LEVEL_CLEAR,
    GAME_WON,
    GAME_LOST
} GameStatus;

typedef enum Booster { BOOSTER_SPEED, BOOSTER_REDUCER, BOOSTER_LIFE, BOOSTER_COUNT } Booster;

/* Something that happened during the last update. */
typedef enum EventType {
    EVENT_ATE_APPLE,        /* value = points */
    EVENT_ATE_GOLDEN,       /* value = points */
    EVENT_GOT_BOOSTER,      /* value = Booster */
    EVENT_TELEPORT,
    EVENT_LOST_LIFE,
    EVENT_GAME_OVER,
    EVENT_LEVEL_CLEAR,
    EVENT_RIVAL_ATE,
    EVENT_RIVAL_TRAPPED     /* value = points */
} EventType;

typedef struct Event {
    EventType type;
    Pos pos;
    int value;
} Event;

#define MAX_EVENTS 16

typedef struct LevelConfig {
    const char *name;
    float step_time;        /* seconds per step: smaller = faster */
    int obstacle_percent;   /* share of the map covered by obstacles */
    bool has_portals;
    bool has_rival;
} LevelConfig;

/* Food that disappears when its time is over (golden apple, mystery box). */
typedef struct TimedItem {
    bool active;
    Pos pos;
    float time_left;
} TimedItem;

typedef struct Game {
    GameStatus status;
    Map *map;
    Snake *snake;
    bool waiting;           /* true until the first turn after a (re)spawn */

    int level;              /* 1 .. LEVEL_COUNT */
    int score;
    int lives;
    int food_eaten;         /* in this level */
    int food_goal;          /* needed to clear this level */

    int combo;              /* score multiplier, 1 .. MAX_COMBO */
    float combo_left;       /* seconds until the combo is lost */
    float speed_left;       /* seconds of Speed Booster left */
    float step_timer;       /* time since the last step */

    Direction turns[TURN_QUEUE_SIZE];
    int turn_count;

    bool has_apple;
    Pos apple;
    TimedItem golden;
    TimedItem mystery;

    int portal_count;       /* 0 or 2 */
    Pos portals[2];

    Snake *rival;           /* NULL while there is no rival on the map */
    float rival_timer;
    float rival_respawn;

    Event events[MAX_EVENTS];
    int event_count;
} Game;

/* Creates a game at level 1. Returns NULL for a bad size or if out of memory. */
Game *game_create(int width, int height);
void game_destroy(Game *game);

/* Starts the next level; keeps score and lives. Returns false on failure. */
bool game_next_level(Game *game);

/* Requests a turn. Reversing onto the own neck is ignored. */
void game_turn(Game *game, Direction dir);

/* Lets `dt` seconds pass. Clears and refills game->events. */
void game_update(Game *game, float dt);

/* Gives the player a booster. The type is normally chosen with rand(). */
void game_apply_booster(Game *game, Booster booster, Pos pos);

LevelConfig level_config(int level);
float game_step_time(const Game *game);
float game_rival_step_time(const Game *game);
float game_item_lifetime(const Game *game);
float game_combo_window(const Game *game);

#endif
