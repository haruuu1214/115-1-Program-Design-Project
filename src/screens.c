/*
 * screens.c - see screens.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "screens.h"

#include "raylib.h"
#include "render.h"

#define CENTER_X (SCREEN_WIDTH / 2)

/* ---- Building blocks -------------------------------------------------------------------- */

static bool button(Rectangle area, const char *text, Color color)
{
    bool hover = CheckCollisionPointRec(GetMousePosition(), area);
    DrawRectangleRounded(area, 0.35f, 8, hover ? ColorBrightness(color, 0.2f) : color);
    render_text_centered(text, (int)(area.x + area.width / 2),
                         (int)(area.y + area.height / 2) - 10, 20, WHITE);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static bool confirm_pressed(const KeyList *keys)
{
    return input_pressed(keys, KEY_ENTER) || input_pressed(keys, KEY_KP_ENTER) || input_pressed(keys, KEY_SPACE);
}

/* Darkens the game and draws an empty box; returns the top of the box. */
static int message_box(int height, const char *title, Color title_color)
{
    int top = (SCREEN_HEIGHT - height) / 2;
    DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.55f));
    Rectangle box = {CENTER_X - 260, (float)top, 520, (float)height};
    DrawRectangleRounded(box, 0.06f, 8, (Color){28, 30, 48, 255});
    DrawRectangleRoundedLinesEx(box, 0.06f, 8, 3, title_color);
    render_text_centered(title, CENTER_X, top + 30, 40, title_color);
    return top;
}

/* ---- Setup screen --------------------------------------------------------------------------- */

static int field_max(int field) { return field == 0 ? MAP_MAX_WIDTH : MAP_MAX_HEIGHT; }

SetupForm screens_new_form(void) { return (SetupForm){.values = {20, 15}}; }

static bool field_is_valid(const SetupForm *form, int field)
{
    return form->values[field] >= MAP_MIN_SIZE && form->values[field] <= field_max(field);
}

bool screens_form_is_valid(const SetupForm *form)
{
    return field_is_valid(form, 0) && field_is_valid(form, 1);
}

static void change_value(SetupForm *form, int field, int amount)
{
    int value = form->values[field] + amount;
    if (value < MAP_MIN_SIZE) value = MAP_MIN_SIZE;
    if (value > field_max(field)) value = field_max(field);
    form->values[field] = value;
    form->focus = field;
    form->typing = false;
}

/* Returns true if a key changed the form. */
static bool read_form_keys(SetupForm *form, const KeyList *keys)
{
    bool changed = false;
    if (input_pressed(keys, KEY_TAB) || input_pressed(keys, KEY_UP) || input_pressed(keys, KEY_DOWN)
        || input_pressed(keys, KEY_W) || input_pressed(keys, KEY_S)) {
        form->focus = 1 - form->focus;
        form->typing = false;
        changed = true;
    }
    if (input_pressed(keys, KEY_LEFT) || input_pressed(keys, KEY_A)) {
        change_value(form, form->focus, -1);
        changed = true;
    }
    if (input_pressed(keys, KEY_RIGHT) || input_pressed(keys, KEY_D)) {
        change_value(form, form->focus, 1);
        changed = true;
    }

    int *value = &form->values[form->focus];
    if (input_pressed(keys, KEY_BACKSPACE)) {
        *value /= 10;
        form->typing = true;
        changed = true;
    }
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (c < '0' || c > '9') continue;
        int digit = c - '0';
        *value = (form->typing && *value < 10) ? *value * 10 + digit : digit;
        form->typing = true;
        changed = true;
    }
    return changed;
}

/* Draws one number field with its - and + buttons; true if it was clicked. */
static bool draw_field(SetupForm *form, int field, const char *label, int y)
{
    const Color blue = {70, 90, 150, 255};
    bool focused = form->focus == field;
    bool valid = field_is_valid(form, field);
    Rectangle box = {CENTER_X - 10, (float)y, 100, 50};
    bool changed = false;

    DrawText(label, CENTER_X - 230, y + 6, 20, RAYWHITE);
    DrawText(TextFormat("%d to %d", MAP_MIN_SIZE, field_max(field)), CENTER_X - 230, y + 30, 20,
             valid ? Fade(WHITE, 0.5f) : (Color){255, 120, 120, 255});

    if (button((Rectangle){box.x - 60, box.y, 50, 50}, "-", blue)) {
        change_value(form, field, -1);
        changed = true;
    }
    if (button((Rectangle){box.x + 110, box.y, 50, 50}, "+", blue)) {
        change_value(form, field, 1);
        changed = true;
    }
    if (CheckCollisionPointRec(GetMousePosition(), box) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        form->focus = field;
        form->typing = false;
        changed = true;
    }

    DrawRectangleRounded(box, 0.2f, 8, (Color){14, 16, 30, 255});
    DrawRectangleRoundedLinesEx(box, 0.2f, 8, focused ? 3 : 1,
                                !valid ? RED : focused ? GOLD : Fade(WHITE, 0.4f));
    render_text_centered(form->values[field] > 0 ? TextFormat("%d", form->values[field]) : "_",
                         (int)(box.x + 50), y + 11, 30, valid ? WHITE : (Color){255, 120, 120, 255});
    return changed;
}

static void draw_legend_line(Color color, const char *text, int x, int y)
{
    DrawCircle(x, y + 10, 8, color);
    DrawText(text, x + 20, y, 20, Fade(WHITE, 0.85f));
}

ScreenAction screens_setup(SetupForm *form, const KeyList *keys)
{
    bool changed = read_form_keys(form, keys);

    render_text_centered("SNAKE ODYSSEY", CENTER_X + 4, 98, 70, (Color){40, 110, 60, 255});
    render_text_centered("SNAKE ODYSSEY", CENTER_X, 94, 70, (Color){255, 235, 90, 255});
    render_text_centered("Five worlds. One hungry snake.", CENTER_X, 168, 20, Fade(WHITE, 0.7f));

    if (draw_field(form, 0, "Map width", 206)) changed = true;
    if (draw_field(form, 1, "Map length", 270)) changed = true;

    bool valid = screens_form_is_valid(form);
    bool clicked = button((Rectangle){CENTER_X - 270, 350, 260, 56}, "START  (Enter)",
                          valid ? (Color){50, 150, 80, 255} : (Color){80, 80, 90, 255});
    bool leaderboard = button((Rectangle){CENTER_X + 10, 350, 260, 56},
                              "LEADERBOARD  (L)", (Color){70, 90, 150, 255});

    DrawRectangleRounded((Rectangle){CENTER_X - 400, 440, 800, 210}, 0.08f, 8, Fade(BLACK, 0.35f));
    DrawText("CONTROLS", CENTER_X - 370, 460, 20, GOLD);
    DrawText("W A S D / arrows: turn", CENTER_X - 370, 495, 20, RAYWHITE);
    DrawText("Touch screen: swipe", CENTER_X - 370, 525, 20, RAYWHITE);
    DrawText("P pause    M sound", CENTER_X - 370, 555, 20, RAYWHITE);

    DrawText("MYSTERY BOX = RANDOM BOOSTER", CENTER_X + 10, 460, 20, (Color){215, 160, 255, 255});
    draw_legend_line(render_booster_color(BOOSTER_SPEED), "Speed: faster, x2 points", CENTER_X + 20, 495);
    draw_legend_line(render_booster_color(BOOSTER_REDUCER), "Reducer: shorter snake", CENTER_X + 20, 525);
    draw_legend_line(render_booster_color(BOOSTER_LIFE), "Life: survive one crash", CENTER_X + 20, 555);
    draw_legend_line(GOLD, "Golden apple: big bonus", CENTER_X + 20, 610);

    if (valid && (clicked || confirm_pressed(keys))) return ACTION_START;
    if (leaderboard || input_pressed(keys, KEY_L)) return ACTION_LEADERBOARD;
    return changed ? ACTION_CLICK : ACTION_NONE;
}

ScreenAction screens_leaderboard(const Leaderboard *board, int new_place, const KeyList *keys)
{
    render_text_centered("LEADERBOARD", CENTER_X, 110, 50, GOLD);
    if (board->count == 0)
        render_text_centered("No scores yet", CENTER_X, 300, 20, RAYWHITE);
    for (int i = 0; i < board->count; i++)
        render_text_centered(TextFormat("%d.   %d", i + 1, board->scores[i]),
                             CENTER_X, 220 + i * 60, 30, i == new_place ? GOLD : RAYWHITE);

    bool back = button((Rectangle){CENTER_X - 130, 600, 260, 56},
                       "BACK  (Esc)", (Color){150, 60, 70, 255});
    if (back || input_pressed(keys, KEY_ESCAPE)) return ACTION_BACK;
    return ACTION_NONE;
}

/* ---- Message boxes ------------------------------------------------------------------------------ */

ScreenAction screens_level_clear(const Game *game, const KeyList *keys)
{
    int next = game->level + 1;
    LevelConfig config = level_config(next);
    int top = message_box(320, "LEVEL CLEAR!", (Color){150, 230, 130, 255});
    render_text_centered(TextFormat("Score %d", game->score), CENTER_X, top + 90, 30, WHITE);
    render_text_centered(TextFormat("Next: Level %d - %s", next, config.name),
                         CENTER_X, top + 145, 20, GOLD);

    bool big_enough = game->map->width * game->map->height >= RIVAL_MIN_CELLS;
    const char *news = "Faster, with more obstacles";
    if (config.has_rival && big_enough)
        news = "A rival snake wants your apples. Trap it for a bonus!";
    else if (config.has_portals)
        news = "Portals: go in one, come out of the other";
    /* Long hints use a smaller font so they stay inside the box. */
    render_text_centered(news, CENTER_X, top + 180, MeasureText(news, 20) > 490 ? 17 : 20, RAYWHITE);

    bool clicked = button((Rectangle){CENTER_X - 130, (float)top + 235, 260, 52},
                          "CONTINUE  (Enter)", (Color){50, 150, 80, 255});
    return clicked || confirm_pressed(keys) ? ACTION_CONTINUE : ACTION_NONE;
}

ScreenAction screens_pause(const KeyList *keys)
{
    int top = message_box(260, "PAUSED", GOLD);
    bool resume = button((Rectangle){CENTER_X - 150, (float)top + 100, 300, 50},
                         "RESUME  (P)", (Color){50, 150, 80, 255});
    bool leave = button((Rectangle){CENTER_X - 150, (float)top + 170, 300, 50},
                        "BACK TO MENU  (N)", (Color){150, 60, 70, 255});
    if (leave || input_pressed(keys, KEY_N)) return ACTION_NEW_GAME;
    if (resume || confirm_pressed(keys) || input_pressed(keys, KEY_P) || input_pressed(keys, KEY_ESCAPE))
        return ACTION_CONTINUE;
    return ACTION_NONE;
}

ScreenAction screens_game_end(const Game *game, const KeyList *keys)
{
    bool won = game->status == GAME_WON;
    int top = message_box(330, won ? "YOU WIN!" : "GAME OVER",
                          won ? GOLD : (Color){255, 100, 110, 255});
    render_text_centered(won ? "All five worlds are clear. Amazing!"
                             : TextFormat("You reached level %d - %s", game->level,
                                          level_config(game->level).name),
                         CENTER_X, top + 85, 20, RAYWHITE);
    render_text_centered(TextFormat("Score %d", game->score), CENTER_X, top + 120, 30, WHITE);

    render_text_centered("Do you want to start a new game?", CENTER_X, top + 200, 20, RAYWHITE);
    bool yes = button((Rectangle){CENTER_X - 220, (float)top + 245, 210, 52},
                      "NEW GAME  (Y)", (Color){50, 150, 80, 255});
    bool no = button((Rectangle){CENTER_X + 10, (float)top + 245, 210, 52},
                     "QUIT  (N)", (Color){150, 60, 70, 255});
    if (yes || input_pressed(keys, KEY_Y)) return ACTION_NEW_GAME;
    if (no || input_pressed(keys, KEY_N)) return ACTION_QUIT;
    return ACTION_NONE;
}

bool screens_sound_button(bool muted, const KeyList *keys)
{
    Rectangle area = {SCREEN_WIDTH - 200, 54, 184, 34};
    Color color = muted ? (Color){150, 60, 70, 255} : (Color){60, 80, 100, 255};
    bool clicked = button(area, muted ? "SOUND OFF (M)" : "SOUND ON (M)", color);
    return clicked || input_pressed(keys, KEY_M);
}

void screens_goodbye(void)
{
    render_text_centered("Thanks for playing!", CENTER_X, 300, 40, GOLD);
    render_text_centered("Reload the page to play again.", CENTER_X, 370, 20, RAYWHITE);
}

void screens_waiting_hint(const Game *game)
{
    const char *text = game->lives > START_LIVES ? "Press W, S or D to move (extra life ready)"
                                                 : "Press W, S or D to move";
    int width = MeasureText(text, 20) + 40;
    DrawRectangleRounded((Rectangle){(float)(CENTER_X - width / 2), HUD_HEIGHT + 30, (float)width, 44},
                         0.5f, 8, Fade(BLACK, 0.75f));
    render_text_centered(text, CENTER_X, HUD_HEIGHT + 42, 20, WHITE);
}
