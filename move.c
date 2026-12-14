#include "maze.h"

void player_init(const Maze *maze, PlayerState *player)
{
    if (!player) {
        return;
    }

    player->pos.r = -1;
    player->pos.c = -1;
    player->pos.steps = 0;
    player->steps = 0;
    player->coins_collected = 0;
    player->finished = false;

    if (!maze || !maze->cells) {
        return;
    }

    player->pos = maze->start;
    player->pos.steps = 0;
}

bool player_move(Maze *maze, PlayerState *player, char direction)
{
    if (!maze || !player || !maze->cells) {
        return false;
    }
    if (maze->rows <= 0 || maze->cols <= 0 || player->finished) {
        return false;
    }
    if (player->pos.r < 0 || player->pos.r >= maze->rows ||
        player->pos.c < 0 || player->pos.c >= maze->cols) {
        return false;
    }

    int r = player->pos.r;
    int c = player->pos.c;

    if (direction == 'W' || direction == 'w') {
        r--;
    } else if (direction == 'S' || direction == 's') {
        r++;
    } else if (direction == 'A' || direction == 'a') {
        c--;
    } else if (direction == 'D' || direction == 'd') {
        c++;
    } else {
        return false;
    }

    if (r < 0 || r >= maze->rows || c < 0 || c >= maze->cols) {
        return false;
    }

    int index = r * maze->cols + c;
    char cell = maze->cells[index];
    if (cell == CELL_WALL) {
        return false;
    }

    player->pos.r = r;
    player->pos.c = c;
    player->pos.steps = player->steps + 1;
    player->steps++;

    if (cell == CELL_COIN) {
        player->coins_collected++;
        maze->cells[index] = CELL_FLOOR;
    }

    if (cell == CELL_EXIT) {
        player->finished = true;
    }

    return true;
}
