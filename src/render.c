#include "maze.h"

#include <stdio.h>
#include <stdlib.h>

static bool cell_in_bounds(const Maze *maze, int r, int c)
{
    return r >= 0 && r < maze->rows && c >= 0 && c < maze->cols;
}

static unsigned char *build_path_mask(const Maze *maze, const PathResult *path)
{
    if (!path || !path->found || !path->path || path->path_count <= 0) {
        return NULL;
    }

    size_t total = (size_t)maze->rows * (size_t)maze->cols;
    unsigned char *mask = (unsigned char *)calloc(total, sizeof(unsigned char));
    if (!mask) {
        return NULL;
    }

    for (int i = 0; i < path->path_count; i++) {
        Point p = path->path[i];
        if (cell_in_bounds(maze, p.r, p.c)) {
            mask[p.r * maze->cols + p.c] = 1;
        }
    }
    return mask;
}

void maze_print(const Maze *maze, const PlayerState *player, const PathResult *path)
{
    if (!maze || !maze->cells || maze->rows <= 0 || maze->cols <= 0) {
        printf("Лабиринт не загружен.\n");
        return;
    }

    unsigned char *path_mask = build_path_mask(maze, path);

    printf("Лабиринт %dx%d\n", maze->rows, maze->cols);
    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            int index = r * maze->cols + c;
            char ch = maze->cells[index];

            if (player && player->pos.r == r && player->pos.c == c) {
                ch = '@';
            } else if (path_mask && path_mask[index] &&
                       ch != CELL_START && ch != CELL_EXIT) {
                ch = CELL_PATH;
            }

            putchar(ch);
        }
        putchar('\n');
    }

    free(path_mask);
}

bool maze_save_route(const char *filename, const Maze *maze, const PathResult *path,
                     int coins_collected)
{
    if (!filename || !maze || !maze->cells || maze->rows <= 0 || maze->cols <= 0) {
        return false;
    }

    FILE *fp = fopen(filename, "w");
    if (!fp) {
        return false;
    }

    bool has_path = path && path->found && path->path && path->path_count > 0;
    unsigned char *path_mask = build_path_mask(maze, path);

    fprintf(fp, "# route %dx%d steps=%d coins=%d\n",
            maze->rows, maze->cols, has_path ? path->length : 0, coins_collected);

    for (int r = 0; r < maze->rows; r++) {
        for (int c = 0; c < maze->cols; c++) {
            int index = r * maze->cols + c;
            char ch = maze->cells[index];

            if (path_mask && path_mask[index] &&
                ch != CELL_START && ch != CELL_EXIT) {
                ch = CELL_PATH;
            }

            if (fputc(ch, fp) == EOF) {
                free(path_mask);
                fclose(fp);
                return false;
            }
        }
        if (fputc('\n', fp) == EOF) {
            free(path_mask);
            fclose(fp);
            return false;
        }
    }

    free(path_mask);

    if (ferror(fp)) {
        fclose(fp);
        return false;
    }

    return fclose(fp) == 0;
}
