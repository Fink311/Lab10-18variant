#include "maze.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_MAZE_FILE "examples/maze.txt"
#define DEFAULT_ROUTE_FILE "route.txt"

static void trim_newline(char *line)
{
    size_t len = strlen(line);
    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
        line[--len] = '\0';
    }
}

static bool read_line(const char *prompt, char *buf, size_t size)
{
    if (prompt) {
        fputs(prompt, stdout);
    }
    fflush(stdout);

    if (!fgets(buf, (int)size, stdin)) {
        return false;
    }

    /* Если строка не поместилась, дочитываем её до конца, чтобы остаток
       не воспринимался как следующий пункт меню. */
    if (strchr(buf, '\n') == NULL) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
        }
    }

    trim_newline(buf);
    return true;
}

static bool parse_int(const char *text, int *value)
{
    if (!text || !value) {
        return false;
    }

    errno = 0;
    char *end = NULL;
    long v = strtol(text, &end, 10);
    if (text == end || errno == ERANGE || v < INT_MIN || v > INT_MAX) {
        return false;
    }

    while (*end) {
        if (!isspace((unsigned char)*end)) {
            return false;
        }
        end++;
    }

    *value = (int)v;
    return true;
}

static bool parse_uint(const char *text, unsigned int *value)
{
    if (!text || !value) {
        return false;
    }

    errno = 0;
    char *end = NULL;
    unsigned long v = strtoul(text, &end, 10);
    if (text == end || errno == ERANGE || v > UINT_MAX) {
        return false;
    }

    while (*end) {
        if (!isspace((unsigned char)*end)) {
            return false;
        }
        end++;
    }

    *value = (unsigned int)v;
    return true;
}

static bool prompt_int(const char *prompt, int default_value, int *value)
{
    char line[64];
    if (!read_line(prompt, line, sizeof(line))) {
        return false;
    }
    if (line[0] == '\0') {
        *value = default_value;
        return true;
    }
    if (!parse_int(line, value)) {
        printf("Нужно целое число.\n");
        return false;
    }
    return true;
}

static bool prompt_uint(const char *prompt, unsigned int default_value,
                        unsigned int *value)
{
    char line[64];
    if (!read_line(prompt, line, sizeof(line))) {
        return false;
    }
    if (line[0] == '\0') {
        *value = default_value;
        return true;
    }
    if (!parse_uint(line, value)) {
        printf("Нужно неотрицательное целое число.\n");
        return false;
    }
    return true;
}

static void print_menu(void)
{
    printf("\n");
    printf("==================================================\n");
    printf("              ЛАБИРИНТ — вариант 18\n");
    printf("==================================================\n");
    printf("  1. Загрузить лабиринт из файла\n");
    printf("  2. Сгенерировать случайный лабиринт\n");
    printf("  3. Показать карту\n");
    printf("  4. Найти кратчайший путь (BFS)\n");
    printf("  5. Пройти лабиринт вручную (W/A/S/D)\n");
    printf("  6. Сохранить маршрут в route.txt\n");
    printf("  0. Выход\n");
    printf("==================================================\n");
}

static void print_status(const Maze *maze, const PathResult *path,
                         const PlayerState *player, bool has_maze,
                         bool has_path, bool has_player)
{
    if (!has_maze) {
        printf("Карта: не загружена\n");
        return;
    }

    Point exit_pt = maze->exit_pos;
    if (has_path && path->found && path->path_count > 0) {
        exit_pt = path->path[path->path_count - 1];
    }

    printf("Карта: %dx%d | старт (%d,%d) | выход (%d,%d) | монет: %d\n",
           maze->rows, maze->cols, maze->start.r, maze->start.c,
           exit_pt.r, exit_pt.c, maze->total_coins);

    if (has_path) {
        if (path->found) {
            printf("Кратчайший путь: %d шагов\n", path->length);
        } else {
            printf("Кратчайший путь: не найден\n");
        }
    }

    if (has_player) {
        printf("Игрок: (%d,%d) | шагов: %d | собрано монет: %d%s\n",
               player->pos.r, player->pos.c, player->steps,
               player->coins_collected,
               player->finished ? " | ВЫХОД ДОСТИГНУТ" : "");
    }
}

static void reset_state(Maze *maze, PathResult *path, bool *has_maze,
                        bool *has_path, bool *has_player)
{
    path_result_free(path);
    maze_free(maze);
    *has_maze = false;
    *has_path = false;
    *has_player = false;
}

static void load_maze(Maze *maze, PathResult *path, bool *has_maze,
                      bool *has_path, bool *has_player)
{
    char filename[260];
    if (!read_line("Путь к файлу [examples/maze.txt]: ", filename,
                   sizeof(filename))) {
        return;
    }
    if (filename[0] == '\0') {
        strcpy(filename, DEFAULT_MAZE_FILE);
    }

    Maze loaded = {0};
    MazeStatus status = maze_load_from_file(filename, &loaded);
    printf("%s\n", maze_status_message(status));
    if (status == MAZE_OK) {
        reset_state(maze, path, has_maze, has_path, has_player);
        *maze = loaded;
        *has_maze = true;
        maze_print(maze, NULL, NULL);
    }
}

static void generate_maze(Maze *maze, PathResult *path, bool *has_maze,
                          bool *has_path, bool *has_player)
{
    int rows = 15;
    int cols = 21;
    unsigned int seed = 42;

    if (!prompt_int("Строк [15]: ", 15, &rows)) {
        return;
    }
    if (rows < MAZE_MIN_DIM || rows > MAZE_MAX_DIM) {
        printf("Строк должно быть от %d до %d.\n", MAZE_MIN_DIM, MAZE_MAX_DIM);
        return;
    }
    if (!prompt_int("Столбцов [21]: ", 21, &cols)) {
        return;
    }
    if (cols < MAZE_MIN_DIM || cols > MAZE_MAX_DIM) {
        printf("Столбцов должно быть от %d до %d.\n", MAZE_MIN_DIM, MAZE_MAX_DIM);
        return;
    }
    if (!prompt_uint("Случайное зерно [42]: ", 42, &seed)) {
        return;
    }

    Maze generated = {0};
    MazeStatus status = maze_generate_random(rows, cols, seed, &generated);
    if (status != MAZE_OK) {
        printf("%s\n", maze_status_message(status));
        return;
    }

    reset_state(maze, path, has_maze, has_path, has_player);
    *maze = generated;
    *has_maze = true;
    printf("Сгенерирован лабиринт %dx%d, монет: %d\n",
           maze->rows, maze->cols, maze->total_coins);
    maze_print(maze, NULL, NULL);
}

static bool ensure_path(const Maze *maze, PathResult *path, bool *has_path)
{
    if (*has_path && path->found) {
        return true;
    }

    if (*has_path) {
        path_result_free(path);
    }

    *path = maze_find_shortest_path(maze);
    *has_path = true;
    return path->found;
}

static void find_path(Maze *maze, PathResult *path, bool has_maze,
                      bool *has_path, bool has_player,
                      const PlayerState *player)
{
    if (!has_maze) {
        printf("Сначала загрузите или сгенерируйте лабиринт.\n");
        return;
    }

    if (!ensure_path(maze, path, has_path)) {
        printf("Кратчайший путь не найден.\n");
        return;
    }

    printf("Кратчайший путь: %d шагов.\n", path->length);
    maze_print(maze, has_player ? player : NULL, path);
}

static void play_maze(Maze *maze, PathResult *path, bool has_maze,
                      bool has_path, bool *has_player, PlayerState *player)
{
    if (!has_maze) {
        printf("Сначала загрузите или сгенерируйте лабиринт.\n");
        return;
    }

    player_init(maze, player);
    *has_player = true;

    for (;;) {
        maze_print(maze, player, has_path ? path : NULL);
        printf("Игрок: (%d,%d) | шагов: %d | монет: %d\n",
               player->pos.r, player->pos.c, player->steps,
               player->coins_collected);

        char line[64];
        if (!read_line("Ход (W/A/S/D, q — выход в меню): ", line,
                       sizeof(line))) {
            break;
        }
        if (line[0] == '\0') {
            continue;
        }
        if (line[0] == 'q' || line[0] == 'Q' || line[0] == '0') {
            break;
        }

        if (!player_move(maze, player, line[0])) {
            printf("Туда нельзя: стена, край карты или неверная команда.\n");
            continue;
        }

        if (player->finished) {
            printf("\nВыход достигнут! Шагов: %d, монет собрано: %d.\n",
                   player->steps, player->coins_collected);
            maze_print(maze, player, has_path ? path : NULL);
            break;
        }
    }
}

static void save_route(Maze *maze, PathResult *path, bool has_maze,
                       bool *has_path_ptr, bool has_player,
                       const PlayerState *player)
{
    if (!has_maze) {
        printf("Сначала загрузите или сгенерируйте лабиринт.\n");
        return;
    }

    if (!ensure_path(maze, path, has_path_ptr)) {
        printf("Кратчайший путь не найден, сохранять нечего.\n");
        return;
    }

    char filename[260];
    if (!read_line("Имя файла [route.txt]: ", filename, sizeof(filename))) {
        return;
    }
    if (filename[0] == '\0') {
        strcpy(filename, DEFAULT_ROUTE_FILE);
    }

    int coins = has_player ? player->coins_collected : 0;
    if (maze_save_route(filename, maze, path, coins)) {
        printf("Маршрут сохранён в %s\n", filename);
    } else {
        printf("Не удалось сохранить маршрут в %s\n", filename);
    }
}

int main(void)
{
    Maze maze = {0};
    PathResult path = {0};
    PlayerState player = {0};
    bool has_maze = false;
    bool has_path = false;
    bool has_player = false;

    printf("Лабиринт: поиск кратчайшего пути и прохождение героя.\n");

    for (;;) {
        print_menu();
        print_status(&maze, &path, &player, has_maze, has_path, has_player);

        char line[64];
        if (!read_line("Выбор: ", line, sizeof(line))) {
            break;
        }
        if (line[0] == '\0') {
            continue;
        }

        int choice = -1;
        if (!parse_int(line, &choice)) {
            printf("Введите номер пункта меню.\n");
            continue;
        }

        switch (choice) {
            case 0:
                goto done;
            case 1:
                load_maze(&maze, &path, &has_maze, &has_path, &has_player);
                break;
            case 2:
                generate_maze(&maze, &path, &has_maze, &has_path,
                              &has_player);
                break;
            case 3:
                if (has_maze) {
                    maze_print(&maze, has_player ? &player : NULL,
                               has_path ? &path : NULL);
                } else {
                    printf("Сначала загрузите или сгенерируйте лабиринт.\n");
                }
                break;
            case 4:
                find_path(&maze, &path, has_maze, &has_path, has_player,
                          &player);
                break;
            case 5:
                play_maze(&maze, &path, has_maze, has_path, &has_player,
                          &player);
                break;
            case 6:
                save_route(&maze, &path, has_maze, &has_path,
                           has_player, &player);
                break;
            default:
                printf("Нет такого пункта меню.\n");
                break;
        }
    }

done:
    path_result_free(&path);
    maze_free(&maze);
    printf("До встречи!\n");
    return 0;
}
