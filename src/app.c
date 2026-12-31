/*
 * app.c - see app.h.
 *
 * Screens and how they follow each other:
 *
 *   SETUP -> PLAYING <-> PAUSED
 *              |  ^
 *              v  |
 *         LEVEL_CLEAR          (after each level but the last)
 *              |
 *           GAME_END -> SETUP  (new game)  or  GOODBYE (quit)
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "app.h"

#include "audio.h"
#include "effects.h"
#include "game.h"
#include "input.h"
#include "raylib.h"
#include "render.h"
#include "screens.h"
#include "leaderboard.h"

#include <stdlib.h>

typedef enum Screen {
    SCREEN_SETUP,
    SCREEN_PLAYING,
    SCREEN_PAUSED,
    SCREEN_LEVEL_CLEAR,
    SCREEN_GAME_END,
    SCREEN_GOODBYE,
    SCREEN_LEADERBOARD
} Screen;

struct App {
    Screen screen;
    SetupForm form;
    Game *game;         /* NULL while no game is running */
    Audio *audio;
    Effects effects;
    Vector2 touch_start;
    bool swiping;
    Leaderboard board;
    int new_place;
};

/* ---- Life cycle ----------------------------------------------------------------------------- */

App *app_create(void)
{
    App *app = calloc(1, sizeof *app);
    if (app == NULL) return NULL;

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Snake Odyssey");
    SetExitKey(KEY_NULL);       /* Esc pauses instead of closing the window */
    SetTargetFPS(60);

    app->audio = audio_create();
    if (!IsWindowReady() || app->audio == NULL) {
        app_destroy(app);
        return NULL;
    }
    app->form = screens_new_form();
    app->screen = SCREEN_SETUP;

    leaderboard_load(&app->board);
    app->new_place = -1;
    return app;
}

void app_destroy(App *app)
{
    if (app == NULL) return;
    game_destroy(app->game);
    audio_destroy(app->audio);
    if (IsWindowReady()) CloseWindow();
    free(app);
}

/* ---- Input ------------------------------------------------------------------------------------ */

static void read_keyboard(Game *game, const KeyList *keys)
{
    /* In order, because two keys may arrive in the same frame. */
    for (int i = 0; i < keys->count; i++) {
        switch (keys->keys[i]) {
            case KEY_W: case KEY_UP:    game_turn(game, DIR_UP); break;
            case KEY_S: case KEY_DOWN:  game_turn(game, DIR_DOWN); break;
            case KEY_A: case KEY_LEFT:  game_turn(game, DIR_LEFT); break;
            case KEY_D: case KEY_RIGHT: game_turn(game, DIR_RIGHT); break;
            default: break;
        }
    }
}

/* Swipe (or drag with the mouse). Turning again needs no new touch. */
static void read_swipe(App *app)
{
    const float min_distance = 30.0f;
    Vector2 now = GetMousePosition();       /* also follows the first finger */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        app->touch_start = now;
        app->swiping = true;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) app->swiping = false;
    if (!app->swiping) return;

    float dx = now.x - app->touch_start.x;
    float dy = now.y - app->touch_start.y;
    float size_x = dx < 0 ? -dx : dx;
    float size_y = dy < 0 ? -dy : dy;
    if (size_x < min_distance && size_y < min_distance) return;
    if (size_x > size_y) game_turn(app->game, dx > 0 ? DIR_RIGHT : DIR_LEFT);
    else game_turn(app->game, dy > 0 ? DIR_DOWN : DIR_UP);
    app->touch_start = now;
}

/* ---- Events -> sound and effects ----------------------------------------------------------------- */

static void show_event(App *app, Event event, BoardView view)
{
    Effects *effects = &app->effects;
    Vector2 where = render_cell_center(view, event.pos);
    const Color red = {240, 70, 70, 255};
    const Color portal = {120, 200, 255, 255};
    const Color violet = {225, 120, 255, 255};

    switch (event.type) {
    case EVENT_ATE_APPLE:
        audio_play(app->audio, SOUND_EAT);
        effects_burst(effects, where, red, 14);
        effects_popup(effects, where, TextFormat("+%d", event.value), WHITE);
        break;
    case EVENT_ATE_GOLDEN:
        audio_play(app->audio, SOUND_GOLDEN);
        effects_burst(effects, where, GOLD, 30);
        effects_popup(effects, where, TextFormat("+%d", event.value), GOLD);
        break;
    case EVENT_GOT_BOOSTER: {
        Booster booster = (Booster)event.value;
        audio_play(app->audio, SOUND_BOOSTER);
        effects_burst(effects, where, render_booster_color(booster), 30);
        effects_popup(effects, where, render_booster_name(booster), render_booster_color(booster));
        break;
    }
    case EVENT_TELEPORT:
        audio_play(app->audio, SOUND_TELEPORT);
        effects_burst(effects, where, portal, 20);
        break;
    case EVENT_LOST_LIFE:
        audio_play(app->audio, SOUND_CRASH);
        effects_burst(effects, where, red, 40);
        effects_shake(effects, 1.0f);
        break;
    case EVENT_GAME_OVER:
        audio_play(app->audio, SOUND_CRASH);
        audio_play(app->audio, SOUND_GAME_OVER);
        effects_burst(effects, where, red, 60);
        effects_shake(effects, 1.0f);
        break;
    case EVENT_LEVEL_CLEAR:
        audio_play(app->audio, SOUND_LEVEL_CLEAR);
        effects_burst(effects, where, GOLD, 60);
        break;
    case EVENT_RIVAL_ATE:
        effects_burst(effects, where, violet, 10);
        break;
    case EVENT_RIVAL_TRAPPED:
        audio_play(app->audio, SOUND_TRAP);
        effects_burst(effects, where, violet, 40);
        effects_popup(effects, where, TextFormat("RIVAL TRAPPED! +%d", event.value), violet);
        break;
    }
}

static void finish_game(App *app)
{
    app->new_place = leaderboard_add(&app->board, app->game->score);
    if (app->new_place >= 0) leaderboard_save(&app->board);
    app->screen = SCREEN_GAME_END;
}

/* ---- Updating the game ------------------------------------------------------------------------------ */

static void update_playing(App *app, const KeyList *keys, float dt)
{
    if (input_pressed(keys, KEY_P) || input_pressed(keys, KEY_ESCAPE) || !IsWindowFocused()) {
        app->screen = SCREEN_PAUSED;
        return;
    }
    read_keyboard(app->game, keys);
    read_swipe(app);
    game_update(app->game, dt);

    BoardView view = render_board_view(app->game->map);
    for (int i = 0; i < app->game->event_count; i++)
        show_event(app, app->game->events[i], view);

    if (app->game->status == GAME_LEVEL_CLEAR) app->screen = SCREEN_LEVEL_CLEAR;
    else if (app->game->status != GAME_PLAYING) finish_game(app);
}

/* ---- Reacting to the menus ----------------------------------------------------------------------------- */

static void close_game(App *app)
{
    game_destroy(app->game);
    app->game = NULL;
    effects_clear(&app->effects);
    app->screen = SCREEN_SETUP;
}

static void handle_action(App *app, ScreenAction action)
{
    if (action == ACTION_NONE) return;
    audio_play(app->audio, SOUND_CLICK);
    app->swiping = false;

    switch (action) {
    case ACTION_START:
        effects_clear(&app->effects);
        app->game = game_create(app->form.values[0], app->form.values[1]);
        if (app->game != NULL) app->screen = SCREEN_PLAYING;
        break;
    case ACTION_CONTINUE:
        if (app->screen == SCREEN_LEVEL_CLEAR) {
            effects_clear(&app->effects);
            if (!game_next_level(app->game)) {      /* out of memory */
                close_game(app);
                break;
            }
        }
        app->screen = SCREEN_PLAYING;
        break;
    case ACTION_NEW_GAME:
        close_game(app);
        break;
    case ACTION_QUIT:
        close_game(app);
        app->screen = SCREEN_GOODBYE;
        break;
    case ACTION_LEADERBOARD:
        app->screen = SCREEN_LEADERBOARD;
        break;
    case ACTION_BACK:
        app->screen = SCREEN_SETUP;
        break;
    default:
        break;
    }
}

/* ---- Drawing --------------------------------------------------------------------------------------------- */

static void draw_game(const App *app)
{
    BoardView view = render_board_view(app->game->map);
    Vector2 shake = effects_shake_offset(&app->effects);
    view.x += shake.x;
    view.y += shake.y;

    render_background(app->game->level);
    render_board(app->game, view);
    render_hud(app->game);
    effects_draw(&app->effects);
}

/* Draws the current menu on top of everything and returns the decision. */
static ScreenAction run_screen(App *app, const KeyList *keys)
{
    switch (app->screen) {
    case SCREEN_SETUP:       return screens_setup(&app->form, keys);
    case SCREEN_LEADERBOARD: return screens_leaderboard(&app->board, app->new_place, keys);
    case SCREEN_PAUSED:      return screens_pause(keys);
    case SCREEN_LEVEL_CLEAR: return screens_level_clear(app->game, keys);
    case SCREEN_GAME_END:    return screens_game_end(app->game, keys);
    case SCREEN_GOODBYE:
        screens_goodbye();
        return ACTION_NONE;
    default:
        if (app->game->waiting) screens_waiting_hint(app->game);
        return ACTION_NONE;
    }
}

/* ---- One frame --------------------------------------------------------------------------------------------- */

void app_frame(App *app)
{
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;       /* e.g. after the window was dragged */

    KeyList keys = input_read_keys();

    bool entered_paused = false;
    if (app->screen == SCREEN_PLAYING) {
        update_playing(app, &keys, dt);
        entered_paused = app->screen == SCREEN_PAUSED;
    }
    if (app->screen != SCREEN_PAUSED) effects_update(&app->effects, dt);

    bool fast = app->game != NULL && app->game->speed_left > 0.0f;
    audio_update_music(app->audio, app->screen != SCREEN_PLAYING, fast);

    BeginDrawing();
    if (app->game != NULL) draw_game(app);
    else render_background(1);
    ScreenAction action = run_screen(app, &keys);
    /* Drawn last, so it is visible and works on every screen. */
    bool toggle_sound = screens_sound_button(audio_is_muted(app->audio), &keys);
    EndDrawing();
    if (toggle_sound) {
        audio_toggle_mute(app->audio);
        audio_play(app->audio, SOUND_CLICK);
    }

    /* The key that opened the pause menu must not close it in the same frame. */
    if (!entered_paused) handle_action(app, action);
}
