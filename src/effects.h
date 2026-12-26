/*
 * effects.h - short visual effects: particles, floating texts, screen shake.
 * All positions are in screen pixels.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef EFFECTS_H
#define EFFECTS_H

#include "raylib.h"

#define MAX_PARTICLES 256
#define MAX_POPUPS 12

typedef struct Particle {
    Vector2 position;
    Vector2 velocity;
    float life;         /* 1 = new, 0 = gone */
    float size;
    Color color;
} Particle;

typedef struct Popup {
    Vector2 position;
    float life;
    char text[32];
    Color color;
} Popup;

typedef struct Effects {
    Particle particles[MAX_PARTICLES];
    Popup popups[MAX_POPUPS];
    int next_particle;  /* the oldest entry is overwritten first */
    int next_popup;
    float shake;        /* 1 = strong, 0 = none */
} Effects;

void effects_clear(Effects *effects);
void effects_burst(Effects *effects, Vector2 position, Color color, int count);
void effects_popup(Effects *effects, Vector2 position, const char *text, Color color);
void effects_shake(Effects *effects, float strength);
void effects_update(Effects *effects, float dt);
void effects_draw(const Effects *effects);

/* How far the board should be moved this frame. */
Vector2 effects_shake_offset(const Effects *effects);

#endif
