/* test_logic.c — тесты игровой логики The Square.
 * Движок подменяется заглушками; game.lua подключается как есть. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"

static lua_State *L;
static int failures = 0;

static int stub_key  (lua_State *l) { (void)l; lua_pushboolean(l, 0); return 1; }
static int stub_rect (lua_State *l) { (void)l; return 0; }
static int stub_text (lua_State *l) { (void)l; return 0; }
static int stub_quit (lua_State *l) { (void)l; return 0; }

static void check (int cond, const char *msg)
{
    if (cond) {
        printf("ok:   %s\n", msg);
    } else {
        printf("FAIL: %s\n", msg);
        failures++;
    }
}

static int exec (const char *code)
{
    if (luaL_dostring(L, code) != LUA_OK) {
        printf("FAIL: lua: %s\n  in: %s\n", lua_tostring(L, -1), code);
        failures++;
        return 0;
    }
    return 1;
}

/* ---------- Эталонная C-модель для model-based теста ---------- */

static char M[6][6];

static const char T[6][6] = {
    { 'B','B','B','G','W','W' },
    { 'B','B','B','W','G','W' },
    { 'B','B','B','G','W','G' },
    { 'W','G','G','R','R','R' },
    { 'W','G','W','R','R','R' },
    { 'W','G','G','R','R','R' }
};

static void model_reset (void) { memcpy(M, T, sizeof(M)); }

static void model_row_right (int r)
{
    char t = M[r][5];
    for (int c = 5; c > 0; c--) M[r][c] = M[r][c - 1];
    M[r][0] = t;
}

static void model_row_left (int r)
{
    char t = M[r][0];
    for (int c = 0; c < 5; c++) M[r][c] = M[r][c + 1];
    M[r][5] = t;
}

static void model_col_down (int c)
{
    char t = M[5][c];
    for (int r = 5; r > 0; r--) M[r][c] = M[r - 1][c];
    M[0][c] = t;
}

static void model_col_up (int c)
{
    char t = M[0][c];
    for (int r = 0; r < 5; r++) M[r][c] = M[r + 1][c];
    M[5][c] = t;
}

static void model_apply (const char *cmd, int dir)
{
    if (dir < 0) {
        if (cmd[0] >= '1' && cmd[0] <= '6') model_row_left(cmd[0] - '1');
        else if (cmd[0] >= 'A' && cmd[0] <= 'F') model_col_up(cmd[0] - 'A');
    } else {
        if (cmd[0] >= '1' && cmd[0] <= '6') model_row_right(cmd[0] - '1');
        else if (cmd[0] >= 'A' && cmd[0] <= 'F') model_col_down(cmd[0] - 'A');
    }
}

/* Сетка TEST из Lua против модели; verbose=1 — напечатать ячейку расхождения */
static int lua_matches_model (int verbose)
{
    lua_getglobal(L, "TEST");
    for (int r = 0; r < 6; r++) {
        lua_rawgeti(L, -1, r + 1);
        for (int c = 0; c < 6; c++) {
            lua_rawgeti(L, -1, c + 1);
            const char *s = lua_tostring(L, -1);
            int ok = (s != NULL && s[0] == M[r][c] && s[1] == '\0');
            lua_pop(L, 1);
            if (!ok) {
                if (verbose)
                    printf("  cell (row %d, col %d): model=%c lua=%s\n",
                           r + 1, c + 1, M[r][c], s ? s : "nil");
                lua_pop(L, 1);
                return 0;
            }
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return 1;
}

static int lua_apply (const char *cmd, int dir)
{
    lua_getglobal(L, "apply_command");
    lua_getglobal(L, "TEST");
    lua_pushstring(L, cmd);
    lua_pushinteger(L, dir);
    if (lua_pcall(L, 3, 1, 0) != LUA_OK) {
        printf("FAIL: apply_command('%s'): %s\n", cmd, lua_tostring(L, -1));
        lua_pop(L, 1);
        failures++;
        return 0;
    }
    lua_setglobal(L, "TEST");   /* результат возвращаем в TEST, а не выбрасываем */
    return 1;
}

int main (void)
{
    L = luaL_newstate();
    luaL_openlibs(L);
    lua_register(L, "key",  stub_key);
    lua_register(L, "rect", stub_rect);
    lua_register(L, "text", stub_text);
    lua_register(L, "quit", stub_quit);

    if (luaL_dofile(L, "game.lua") != LUA_OK) {
        printf("FAIL: game.lua: %s\n", lua_tostring(L, -1));
        lua_close(L);
        return 1;
    }

    printf("== unit tests ==\n");
    check(exec("assert(is_solved(TARGET))"), "TARGET считается решённым");
    check(exec("assert(is_solved(copy_grid(TARGET)))"), "копия TARGET решена");
    check(exec("assert(not is_solved(shift_row(copy_grid(TARGET), 1)))"),
          "сдвиг строки ломает решение");
    check(exec("local g = shift_row(copy_grid(TARGET), 3);"
               "assert(g[3][1] == TARGET[3][6] and g[3][2] == TARGET[3][1])"),
          "shift_row сдвигает строку вправо по кругу");
    check(exec("local g = shift_col(copy_grid(TARGET), 2);"
               "assert(g[1][2] == TARGET[6][2] and g[2][2] == TARGET[1][2])"),
          "shift_col сдвигает столбец вниз по кругу");
    check(exec("local g = apply_command(copy_grid(TARGET), 'C', -1);"
               "assert(g[1][3] == TARGET[2][3])"),
          "обратный сдвиг столбца идёт вверх");
    check(exec("local _, ok = apply_command(copy_grid(TARGET), 'Z');"
               "assert(not ok)"), "неизвестная команда не меняет сетку");
    check(exec("local _, ok = apply_command(copy_grid(TARGET), 'ab');"
               "assert(not ok)"), "длинная команда не меняет сетку");
    check(exec("local g = copy_grid(TARGET);"
               "for i = 1, 5 do g = shift_row(g, 2) end;"
               "assert(same_grid(g, shift_row_left(copy_grid(TARGET), 2)))"),
          "5 сдвигов вправо = 1 сдвиг влево");

    printf("== model-based tests ==\n");
    srand(20240601);
    int model_ok = 1;
    for (int trial = 0; trial < 100 && model_ok; trial++) {
        char seq[64][2];
        int  dir[64];
        int  n = 20 + rand() % 40;

        model_reset();
        exec("TEST = copy_grid(TARGET)");

        /* прямая последовательность: Lua и модель обязаны совпадать */
        for (int i = 0; i < n; i++) {
            seq[i][0] = (rand() % 2) ? (char)('A' + rand() % 6)
                                     : (char)('1' + rand() % 6);
            seq[i][1] = '\0';
            dir[i] = (rand() % 2) ? 1 : -1;
            model_apply(seq[i], dir[i]);
            if (!lua_apply(seq[i], dir[i]))
                break;
            if (!lua_matches_model(1)) {
                printf("  after step %d: command '%c', dir %d\n",
                       i, seq[i][0], dir[i]);
                model_ok = 0;
                break;
            }
        }
        /* откат теми же командами с обратным направлением: должно решиться */
        for (int i = n - 1; i >= 0 && model_ok; i--) {
            model_apply(seq[i], -dir[i]);
            if (!lua_apply(seq[i], -dir[i]))
                break;
            if (!lua_matches_model(1)) {
                printf("  after undo step %d: command '%c', dir %d\n",
                       i, seq[i][0], -dir[i]);
                model_ok = 0;
                break;
            }
        }
    }
    check(model_ok, "model-based: 100 случайных партий совпали с моделью");
    if (model_ok)
        check(exec("assert(is_solved(TEST))"),
              "после отката скрамбла квадрат снова решён");

    printf("== fuzzing ==\n");
    int fuzz_ok = 1;
    for (int i = 0; i < 20000 && fuzz_ok; i++) {
        char buf[8];
        int len = 1 + rand() % 6;
        for (int j = 0; j < len; j++)
            buf[j] = (char)(33 + rand() % 94);
        buf[len] = '\0';

        lua_getglobal(L, "apply_command");
        lua_getglobal(L, "TEST");
        lua_pushlstring(L, buf, (size_t)len);
        lua_pushinteger(L, (rand() % 2) ? 1 : -1);
        if (lua_pcall(L, 3, 1, 0) != LUA_OK) {
            printf("FAIL: fuzz input '%s': %s\n", buf, lua_tostring(L, -1));
            lua_pop(L, 1);
            failures++;
            fuzz_ok = 0;
        } else {
            lua_pop(L, 1);
        }
    }
    check(fuzz_ok, "фаззинг: 20000 случайных входов без падений");

    printf("\n%s: %d failure(s)\n", failures == 0 ? "PASS" : "FAIL", failures);
    lua_close(L);
    return failures ? 1 : 0;
}
