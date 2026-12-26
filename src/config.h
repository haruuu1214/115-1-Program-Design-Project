/*
 * config.h - every number worth tuning lives here.
 *
 * To feel a change quickly, edit a value (e.g. SPEED_BOOST_FACTOR or the step
 * times in level_config(), game.c), rebuild with "mingw32-make" and run again.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Map ---- */
#define MAP_MIN_SIZE 5          /* smallest width / length (assignment rule) */
#define MAP_MAX_WIDTH 40        /* larger boards would be too small to read */
#define MAP_MAX_HEIGHT 30

/* ---- Snake ---- */
#define SNAKE_START_LENGTH 3
#define SNAKE_MIN_LENGTH 2      /* the Size Reducer never goes below this */
#define TURN_QUEUE_SIZE 2       /* key presses remembered between two steps */

/* ---- Lives ---- */
#define START_LIVES 1
#define MAX_LIVES 5

/* ---- Boosters ---- */
#define SPEED_BOOST_FACTOR 0.6f     /* step time is multiplied by this */
#define SPEED_BOOST_SECONDS 6.0f
#define SPEED_BOOST_SCORE_FACTOR 2  /* reward for surviving at high speed */
#define SIZE_REDUCER_SEGMENTS 3

/* ---- Food ---- */
#define MYSTERY_CHANCE_PERCENT 45   /* chance that an apple also drops a box */
#define GOLDEN_CHANCE_PERCENT 20
#define APPLE_POINTS 10             /* multiplied by level and combo */
#define GOLDEN_POINTS 50
#define MYSTERY_POINTS 20
#define MAX_COMBO 5

/* ---- Levels ---- */
#define LEVEL_COUNT 5
#define LEVEL_MIN_GOAL 3        /* food needed to clear a level... */
#define LEVEL_BASE_GOAL 5       /* ...limited by the size of the map */
#define CELLS_PER_GOAL_FOOD 8

/* ---- Rival snake ---- */
#define RIVAL_MIN_CELLS 100     /* maps smaller than this have no rival */
#define RIVAL_LENGTH 4
#define RIVAL_MAX_LENGTH 9
#define RIVAL_STEP_FACTOR 1.5f  /* the rival is this much slower than you */
#define RIVAL_RESPAWN_SECONDS 5.0f
#define RIVAL_TRAP_POINTS 100

/* ---- Window ---- */
#define SCREEN_WIDTH 960
#define SCREEN_HEIGHT 720
#define HUD_HEIGHT 96

#endif
