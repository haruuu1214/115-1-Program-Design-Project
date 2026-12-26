/*
 * render.c - see render.h.
 *
 * Everything is drawn from simple shapes, so the game needs no image files.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "render.h"

#include <math.h>
#include <stddef.h>

/* ---- Colors ------------------------------------------------------------------------- */

typedef struct Theme {
    Color background;
    Color tile_a;       /* the two colors of the checkerboard */
    Color tile_b;
    Color obstacle;
    Color accent;
} Theme;

static Theme theme_for_level(int level)
{
    static const Theme themes[LEVEL_COUNT] = {
        /* background        tile_a              tile_b              obstacle             accent */
        {{20, 40, 32, 255},  {58, 110, 70, 255}, {52, 101, 64, 255}, {120, 124, 118, 255}, {150, 230, 130, 255}},
        {{52, 34, 22, 255},  {176, 134, 84, 255},{167, 126, 78, 255},{104, 66, 40, 255},   {255, 205, 120, 255}},
        {{16, 30, 54, 255},  {70, 108, 148, 255},{63, 99, 138, 255}, {176, 220, 240, 255}, {150, 225, 255, 255}},
        {{36, 12, 12, 255},  {78, 42, 40, 255},  {70, 36, 35, 255},  {226, 92, 36, 255},   {255, 150, 80, 255}},
        {{10, 8, 24, 255},   {38, 30, 68, 255},  {33, 26, 60, 255},  {112, 84, 190, 255},  {205, 160, 255, 255}},
    };
    if (level < 1) level = 1;
    if (level > LEVEL_COUNT) level = LEVEL_COUNT;
    return themes[level - 1];
}

static Color mix(Color a, Color b, float amount)
{
    return (Color){
        (unsigned char)((float)a.r + ((float)b.r - (float)a.r) * amount),
        (unsigned char)((float)a.g + ((float)b.g - (float)a.g) * amount),
        (unsigned char)((float)a.b + ((float)b.b - (float)a.b) * amount),
        255,
    };
}

const char *render_booster_name(Booster booster)
{
    switch (booster) {
    case BOOSTER_SPEED:   return "SPEED BOOST! x2 points";
    case BOOSTER_REDUCER: return "SIZE REDUCER!";
    default:              return "EXTRA LIFE!";
    }
}

Color render_booster_color(Booster booster)
{
    switch (booster) {
    case BOOSTER_SPEED:   return (Color){255, 200, 60, 255};
    case BOOSTER_REDUCER: return (Color){120, 210, 255, 255};
    default:              return (Color){255, 110, 140, 255};
    }
}

/* ---- Helpers --------------------------------------------------------------------------- */

void render_text_centered(const char *text, int center_x, int y, int size, Color color)
{
    DrawText(text, center_x - MeasureText(text, size) / 2, y, size, color);
}

BoardView render_board_view(const Map *map)
{
    const float margin = 20.0f;
    float room_x = SCREEN_WIDTH - 2 * margin;
    float room_y = SCREEN_HEIGHT - HUD_HEIGHT - 2 * margin;
    float cell = fminf(room_x / (float)map->width, room_y / (float)map->height);
    cell = floorf(fminf(cell, 72.0f));      /* tiny maps should not look huge */
    return (BoardView){
        .x = floorf((SCREEN_WIDTH - cell * (float)map->width) / 2),
        .y = floorf(HUD_HEIGHT + (SCREEN_HEIGHT - HUD_HEIGHT - cell * (float)map->height) / 2),
        .cell = cell,
    };
}

Vector2 render_cell_center(BoardView view, Pos pos)
{
    return (Vector2){view.x + ((float)pos.x + 0.5f) * view.cell,
                     view.y + ((float)pos.y + 0.5f) * view.cell};
}

/* ---- Tiles and items ---------------------------------------------------------------------- */

void render_background(int level) { ClearBackground(theme_for_level(level).background); }

static void draw_obstacle(Vector2 center, float cell, Color color)
{
    float size = cell * 0.92f;
    Rectangle box = {center.x - size / 2, center.y - size / 2, size, size};
    DrawRectangleRounded(box, 0.3f, 4, mix(color, BLACK, 0.45f));
    box.height -= cell * 0.14f;             /* the lighter top gives depth */
    DrawRectangleRounded(box, 0.3f, 4, color);
    box.x += cell * 0.12f;
    box.y += cell * 0.10f;
    box.width *= 0.45f;
    box.height *= 0.18f;
    DrawRectangleRounded(box, 0.8f, 4, Fade(WHITE, 0.35f));
}

static void draw_portal(Vector2 center, float cell)
{
    float time = (float)GetTime();
    DrawCircleV(center, cell * 0.46f, (Color){24, 12, 48, 255});
    for (int i = 0; i < 3; i++) {
        float radius = cell * (0.45f - 0.12f * (float)i);
        float start = time * (160.0f + 60.0f * (float)i) + 120.0f * (float)i;
        DrawRing(center, radius * 0.78f, radius, start, start + 230.0f, 24,
                 mix((Color){90, 220, 255, 255}, (Color){230, 90, 255, 255}, (float)i / 2.0f));
    }
}

static void draw_apple(Vector2 center, float cell, Color color)
{
    float radius = cell * (0.32f + 0.025f * sinf((float)GetTime() * 5.0f));
    DrawCircleV((Vector2){center.x, center.y + cell * 0.1f}, radius, Fade(BLACK, 0.25f));
    DrawCircleV(center, radius, color);
    DrawCircleV((Vector2){center.x - radius * 0.35f, center.y - radius * 0.35f},
                radius * 0.25f, Fade(WHITE, 0.7f));
    DrawLineEx((Vector2){center.x, center.y - radius * 0.8f},
               (Vector2){center.x + cell * 0.05f, center.y - radius * 1.35f},
               cell * 0.07f, (Color){94, 60, 34, 255});
    DrawEllipse((int)(center.x + cell * 0.14f), (int)(center.y - radius * 1.15f),
                cell * 0.1f, cell * 0.055f, (Color){90, 200, 80, 255});
}

static void draw_mystery_box(Vector2 center, float cell)
{
    float size = cell * 0.74f;
    float bob = sinf((float)GetTime() * 4.0f) * cell * 0.04f;
    Rectangle box = {center.x - size / 2, center.y - size / 2 + bob, size, size};
    DrawRectangleRounded(box, 0.25f, 4, (Color){160, 80, 220, 255});
    DrawRectangleRoundedLinesEx(box, 0.25f, 4, fmaxf(1.0f, cell * 0.05f), (Color){235, 200, 255, 255});
    int font = (int)(cell * 0.6f);
    render_text_centered("?", (int)center.x + 1, (int)(center.y + bob - (float)font * 0.45f),
                         font, WHITE);
}

/* A ring that shrinks while the item runs out of time. */
static void draw_time_ring(Vector2 center, float cell, float fraction, Color color)
{
    DrawRing(center, cell * 0.46f, cell * 0.52f, -90.0f, -90.0f + 360.0f * fraction, 32, color);
}

static void draw_tiles(const Game *game, BoardView view)
{
    Theme theme = theme_for_level(game->level);
    float width = view.cell * (float)game->map->width;
    float height = view.cell * (float)game->map->height;
    DrawRectangleRounded((Rectangle){view.x - 8, view.y - 8, width + 16, height + 16},
                         0.02f, 4, mix(theme.accent, BLACK, 0.35f));

    for (int y = 0; y < game->map->height; y++) {
        for (int x = 0; x < game->map->width; x++) {
            Vector2 corner = {view.x + (float)x * view.cell, view.y + (float)y * view.cell};
            DrawRectangleV(corner, (Vector2){view.cell, view.cell},
                           (x + y) % 2 == 0 ? theme.tile_a : theme.tile_b);
        }
    }
}

static void draw_cells(const Game *game, BoardView view)
{
    Theme theme = theme_for_level(game->level);
    float lifetime = game_item_lifetime(game);
    for (int y = 0; y < game->map->height; y++) {
        for (int x = 0; x < game->map->width; x++) {
            Pos pos = {x, y};
            Vector2 center = render_cell_center(view, pos);
            switch (map_get(game->map, pos)) {
            case CELL_OBSTACLE:
                draw_obstacle(center, view.cell, theme.obstacle);
                break;
            case CELL_PORTAL:
                draw_portal(center, view.cell);
                break;
            case CELL_APPLE:
                draw_apple(center, view.cell, (Color){230, 50, 60, 255});
                break;
            case CELL_GOLDEN:
                draw_apple(center, view.cell, (Color){255, 205, 50, 255});
                draw_time_ring(center, view.cell, game->golden.time_left / lifetime, GOLD);
                break;
            case CELL_MYSTERY:
                draw_mystery_box(center, view.cell);
                draw_time_ring(center, view.cell, game->mystery.time_left / lifetime,
                               (Color){235, 200, 255, 255});
                break;
            default:
                break;
            }
        }
    }
}

/* ---- Snakes ----------------------------------------------------------------------------------- */

/*
 * The rules move a snake in whole cells. To make it glide, each segment is
 * drawn between its previous cell and its current cell. The previous cell of a
 * segment is simply the current cell of the segment behind it.
 */
static Pos previous_cell(const Snake *snake, const Segment *segment)
{
    return segment->next != NULL ? segment->next->pos : snake->last_tail;
}

static Vector2 gliding_position(const Snake *snake, const Segment *segment,
                                BoardView view, float progress)
{
    Vector2 to = render_cell_center(view, segment->pos);
    Pos before = previous_cell(snake, segment);
    if (pos_distance(before, segment->pos) != 1) return to;     /* portal jump */
    Vector2 from = render_cell_center(view, before);
    return (Vector2){from.x + (to.x - from.x) * progress, from.y + (to.y - from.y) * progress};
}

static void draw_eyes(Vector2 head, Direction dir, float cell)
{
    Pos unit = pos_move((Pos){0, 0}, dir);
    Vector2 forward = {(float)unit.x, (float)unit.y};
    Vector2 side = {-forward.y, forward.x};
    for (int sign = -1; sign <= 1; sign += 2) {
        Vector2 eye = {
            head.x + forward.x * cell * 0.12f + side.x * cell * 0.19f * (float)sign,
            head.y + forward.y * cell * 0.12f + side.y * cell * 0.19f * (float)sign,
        };
        DrawCircleV(eye, cell * 0.12f, WHITE);
        DrawCircleV((Vector2){eye.x + forward.x * cell * 0.04f, eye.y + forward.y * cell * 0.04f},
                    cell * 0.065f, BLACK);
    }
}

static void draw_snake(const Snake *snake, BoardView view, float progress,
                       Color head_color, Color tail_color)
{
    if (snake == NULL) return;
    int index = snake->length - 1;

    /* From tail to head, so the head is drawn on top. */
    for (const Segment *s = snake->tail; s != NULL; s = s->prev, index--) {
        float amount = (float)index / (float)snake->length;
        Color color = mix(head_color, tail_color, amount);
        float thickness = view.cell * (0.78f - 0.24f * amount);
        Vector2 point = gliding_position(snake, s, view, progress);

        /* Join this segment to the next one through the cell between them,
         * so the body keeps square corners. */
        if (s->next != NULL) {
            Vector2 corner = render_cell_center(view, s->next->pos);
            Vector2 behind = gliding_position(snake, s->next, view, progress);
            if (pos_distance(s->pos, s->next->pos) == 1)
                DrawLineEx(corner, point, thickness, color);
            DrawLineEx(behind, corner, thickness, color);
            DrawCircleV(corner, thickness / 2, color);
        }
        DrawCircleV(point, thickness / 2, color);
    }

    Vector2 head = gliding_position(snake, snake->head, view, progress);
    DrawCircleV(head, view.cell * 0.43f, head_color);
    draw_eyes(head, snake->dir, view.cell);
}

static void draw_player(const Game *game, BoardView view)
{
    float progress = game->waiting ? 1.0f : fminf(1.0f, game->step_timer / game_step_time(game));
    if (game->status != GAME_PLAYING) progress = 1.0f;
    Color head = {255, 235, 90, 255};
    Color tail = {60, 190, 90, 255};
    if (game->speed_left > 0.0f) {
        head = (Color){255, 170, 50, 255};
        tail = (Color){230, 70, 60, 255};
    }
    draw_snake(game->snake, view, progress, head, tail);
}

static void draw_rival(const Game *game, BoardView view)
{
    float progress = fminf(1.0f, game->rival_timer / game_rival_step_time(game));
    draw_snake(game->rival, view, progress, (Color){240, 120, 255, 255}, (Color){120, 60, 200, 255});
}

void render_board(const Game *game, BoardView view)
{
    draw_tiles(game, view);
    draw_cells(game, view);
    draw_rival(game, view);
    draw_player(game, view);
}

/* ---- Status bar ---------------------------------------------------------------------------------- */

static void draw_heart(float x, float y, float size, Color color)
{
    DrawCircleV((Vector2){x - size * 0.25f, y - size * 0.15f}, size * 0.28f, color);
    DrawCircleV((Vector2){x + size * 0.25f, y - size * 0.15f}, size * 0.28f, color);
    DrawTriangle((Vector2){x - size * 0.5f, y - size * 0.02f}, (Vector2){x, y + size * 0.5f},
                 (Vector2){x + size * 0.5f, y - size * 0.02f}, color);
}

static void draw_bar(Rectangle area, float fraction, Color color)
{
    fraction = fmaxf(0.0f, fminf(1.0f, fraction));
    DrawRectangleRounded(area, 1.0f, 8, Fade(WHITE, 0.15f));
    area.width *= fraction;
    if (area.width > 4.0f) DrawRectangleRounded(area, 1.0f, 8, color);
}

void render_hud(const Game *game)
{
    Theme theme = theme_for_level(game->level);
    DrawRectangle(0, 0, SCREEN_WIDTH, HUD_HEIGHT, Fade(BLACK, 0.45f));

    /* Left: level and progress. */
    DrawText(TextFormat("LEVEL %d/%d  %s", game->level, LEVEL_COUNT,
                        level_config(game->level).name), 20, 14, 20, theme.accent);
    draw_bar((Rectangle){20, 44, 260, 14},
             (float)game->food_eaten / (float)game->food_goal, theme.accent);
    DrawText(TextFormat("Food %d / %d    Length %d", game->food_eaten, game->food_goal,
                        game->snake->length), 20, 66, 20, RAYWHITE);

    /* Middle: score and combo, or the Speed Booster timer. */
    render_text_centered(TextFormat("%d", game->score), SCREEN_WIDTH / 2, 10, 40, WHITE);
    if (game->speed_left > 0.0f) {
        Color color = render_booster_color(BOOSTER_SPEED);
        render_text_centered("SPEED x2", SCREEN_WIDTH / 2, 52, 20, color);
        draw_bar((Rectangle){SCREEN_WIDTH / 2 - 70, 78, 140, 8},
                 game->speed_left / SPEED_BOOST_SECONDS, color);
    } else if (game->combo > 1) {
        render_text_centered(TextFormat("COMBO x%d", game->combo), SCREEN_WIDTH / 2, 52, 20, GOLD);
        draw_bar((Rectangle){SCREEN_WIDTH / 2 - 70, 78, 140, 8},
                 game->combo_left / game_combo_window(game), GOLD);
    }

    /* Right: lives and key help (the sound button is drawn by screens.c). */
    for (int i = 0; i < MAX_LIVES; i++)
        draw_heart((float)(SCREEN_WIDTH - 36 - i * 34), 30, 26,
                   i < game->lives ? (Color){255, 80, 110, 255} : (Color){70, 72, 76, 255});
    DrawText("P pause", SCREEN_WIDTH - 292, 62, 20, Fade(WHITE, 0.6f));
}
