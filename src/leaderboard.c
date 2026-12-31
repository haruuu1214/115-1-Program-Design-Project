#include "leaderboard.h"
#include <emscripten/emscripten.h>
#include <stdio.h>
#include <stdlib.h>

int leaderboard_add(Leaderboard *board, int score)
{
    if (score <= 0) return -1;
    
    int place = 0;
    while (place < board->count && board->scores[place] >= score) place++;
    if (place >= LEADERBOARD_SIZE) return -1;

    if (board->count < LEADERBOARD_SIZE) board->count++;
    for (int i = board->count - 1; i > place; i--)
        board->scores[i] = board->scores[i - 1];

    board->scores[place] = score;
    return place;
}

void leaderboard_save(const Leaderboard *board)
{
    char script[256];
    int length = snprintf(script, sizeof script,
                          "try{localStorage.setItem('snake_leaderboard','");
    for (int i = 0; i < board->count; i++)
        length += snprintf(script + length, sizeof script - (size_t)length,
                           i == 0 ? "%d" : ",%d", board->scores[i]);
    snprintf(script + length, sizeof script - (size_t)length, "');}catch(e){}");
    emscripten_run_script(script);
}

void leaderboard_load(Leaderboard *board)
{
    board->count = 0;
    const char *text = emscripten_run_script_string(
        "(function(){try{return localStorage.getItem('snake_leaderboard')||'';}"
        "catch(e){return '';}})()");
    if (text == NULL) return;

    while (*text != '\0') {
        char *end;
        long score = strtol(text, &end, 10);
        if (end == text) break;
        leaderboard_add(board, (int)score);
        text = (*end == ',') ? end + 1 : end;
    }
}