/*
 * main.c - starts the program and runs it frame by frame.
 *
 * An endless loop would freeze the web page, so we give the browser a function
 * to call once per frame instead.
 *
 * AI disclosure: drafted with Claude Code (Anthropic)
 */
#include "app.h"

#include <emscripten/emscripten.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void browser_frame(void *app) { app_frame(app); }

int main(void)
{
    srand((unsigned int)time(NULL));

    App *app = app_create();
    if (app == NULL) {
        fprintf(stderr, "Could not start the game.\n");
        return 1;
    }
    /* 0 = use the frame rate of the browser, 1 = do not return from here.
     * The browser frees all memory when the page is closed. */
    emscripten_set_main_loop_arg(browser_frame, app, 0, 1);
    return 0;
}
