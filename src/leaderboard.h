#ifndef LEADERBOARD_H
#define LEADERBOARD_H
#define LEADERBOARD_SIZE 5

typedef struct Leaderboard {
    int scores[LEADERBOARD_SIZE];
    int count;
} Leaderboard;

void leaderboard_load(Leaderboard *board);
void leaderboard_save(const Leaderboard *board);

int leaderboard_add(Leaderboard *board, int score);

#endif