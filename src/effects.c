/*
 * effects.c - see effects.h.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "effects.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static float random_between(float low, float high)
{
    return low + (high - low) * (float)rand() / (float)RAND_MAX;
}

void effects_clear(Effects *effects) { *effects = (Effects){0}; }

void effects_burst(Effects *effects, Vector2 position, Color color, int count)
{
    for (int i = 0; i < count; i++) {
        float angle = random_between(0.0f, 2.0f * PI);
        float speed = random_between(40.0f, 240.0f);
        effects->particles[effects->next_particle] = (Particle){
            .position = position,
            .velocity = {cosf(angle) * speed, sinf(angle) * speed},
            .life = 1.0f,
            .size = random_between(3.0f, 8.0f),
            .color = color,
        };
        effects->next_particle = (effects->next_particle + 1) % MAX_PARTICLES;
    }
}

void effects_popup(Effects *effects, Vector2 position, const char *text, Color color)
{
    Popup *popup = &effects->popups[effects->next_popup];
    popup->position = (Vector2){position.x, position.y - 36.0f};    /* above the head */
    popup->life = 1.0f;
    popup->color = color;
    snprintf(popup->text, sizeof popup->text, "%s", text);
    effects->next_popup = (effects->next_popup + 1) % MAX_POPUPS;
}

void effects_shake(Effects *effects, float strength) { effects->shake = strength; }

void effects_update(Effects *effects, float dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &effects->particles[i];
        if (p->life <= 0.0f) continue;
        p->life -= dt * 1.8f;
        p->velocity.y += 300.0f * dt;       /* gravity */
        p->position.x += p->velocity.x * dt;
        p->position.y += p->velocity.y * dt;
    }
    for (int i = 0; i < MAX_POPUPS; i++) {
        Popup *popup = &effects->popups[i];
        if (popup->life <= 0.0f) continue;
        popup->life -= dt * 0.9f;
        popup->position.y -= 45.0f * dt;
    }
    effects->shake = fmaxf(0.0f, effects->shake - dt * 2.5f);
}

void effects_draw(const Effects *effects)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        const Particle *p = &effects->particles[i];
        if (p->life <= 0.0f) continue;
        float size = p->size * p->life;
        DrawRectangleV((Vector2){p->position.x - size / 2, p->position.y - size / 2},
                       (Vector2){size, size}, Fade(p->color, p->life));
    }
    for (int i = 0; i < MAX_POPUPS; i++) {
        const Popup *popup = &effects->popups[i];
        if (popup->life <= 0.0f) continue;
        /* Keep the text inside the window even at the edge of the board. */
        int width = MeasureText(popup->text, 20);
        int x = (int)popup->position.x - width / 2;
        if (x > GetScreenWidth() - width - 8) x = GetScreenWidth() - width - 8;
        if (x < 8) x = 8;
        int y = (int)popup->position.y;
        DrawText(popup->text, x + 2, y + 2, 20, Fade(BLACK, popup->life * 0.7f));
        DrawText(popup->text, x, y, 20, Fade(popup->color, popup->life));
    }
}

Vector2 effects_shake_offset(const Effects *effects)
{
    float range = 12.0f * effects->shake;
    return (Vector2){random_between(-range, range), random_between(-range, range)};
}
