/*
 * app.h - the program around the game: which screen is shown, keyboard input,
 * and connecting game events to sounds and effects.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#ifndef APP_H
#define APP_H

typedef struct App App;     /* details are private to app.c */

App *app_create(void);
void app_destroy(App *app);

/* Runs one frame: input, update, drawing. */
void app_frame(App *app);

#endif
