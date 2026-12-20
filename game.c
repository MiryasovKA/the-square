/* game.c — низкоуровневое ядро игры The Square (1981).
 * Платформо-зависимая часть: окно SDL3, рендер, клавиатура, часы.
 * Вся игровая логика — в game.lua. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "lua.h"
#include "lualib.h"
#include "lauxlib.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

SDL_Window   *window;
SDL_Renderer *renderer;
lua_State    *L;
static int    running = 1;
static Uint64 last = 0;

/* ---------- Функции, доступные Lua ---------- */

static void set_color(const char *name)
{
    if      (strcmp(name, "blue")  == 0) SDL_SetRenderDrawColor(renderer,   0,   0, 255, 255);
    else if (strcmp(name, "green") == 0) SDL_SetRenderDrawColor(renderer,   0, 190,   0, 255);
    else if (strcmp(name, "red")   == 0) SDL_SetRenderDrawColor(renderer, 220,   0,   0, 255);
    else if (strcmp(name, "black") == 0) SDL_SetRenderDrawColor(renderer,   0,   0,   0, 255);
    else                                 SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
}

static int lua_rect(lua_State *ls)
{
    SDL_FRect r;
    r.x = (float)luaL_checknumber(ls, 1);
    r.y = (float)luaL_checknumber(ls, 2);
    r.w = (float)luaL_checknumber(ls, 3);
    r.h = (float)luaL_checknumber(ls, 4);
    set_color(luaL_optstring(ls, 5, "white"));
    SDL_RenderFillRect(renderer, &r);
    return 0;
}

static int lua_text(lua_State *ls)
{
    float x = (float)luaL_checknumber(ls, 1);
    float y = (float)luaL_checknumber(ls, 2);
    const char *s = luaL_checkstring(ls, 3);
    set_color(luaL_optstring(ls, 4, "white"));
    SDL_RenderDebugText(renderer, x, y, s);
    return 0;
}

static int lua_key(lua_State *ls)
{
    SDL_Scancode sc = SDL_GetScancodeFromName(luaL_checkstring(ls, 1));
    const bool *keys = SDL_GetKeyboardState(NULL);
    lua_pushboolean(ls, sc != SDL_SCANCODE_UNKNOWN && keys[sc]);
    return 1;
}

static int lua_quit(lua_State *ls)
{
    (void)ls;
    running = 0;
    return 0;
}

/* ---------- Один кадр ---------- */

static void step(void)
{
#ifdef __EMSCRIPTEN__
    if (!running) {
        emscripten_cancel_main_loop();
        return;
    }
#endif
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = 0;
    }

    Uint64 now = SDL_GetTicks();
    double dt = (now - last) / 1000.0;
    last = now;

    if (lua_getglobal(L, "update") == LUA_TFUNCTION) {
        lua_pushnumber(L, dt);
        if (lua_pcall(L, 1, 0, 0) != LUA_OK) {
            fprintf(stderr, "lua: %s\n", lua_tostring(L, -1));
            lua_pop(L, 1);
            running = 0;
        }
    }

    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (lua_getglobal(L, "draw") == LUA_TFUNCTION) {
        if (lua_pcall(L, 0, 0, 0) != LUA_OK) {
            fprintf(stderr, "lua: %s\n", lua_tostring(L, -1));
            lua_pop(L, 1);
            running = 0;
        }
    }
    SDL_RenderPresent(renderer);
}

int main(void)
{
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    window = SDL_CreateWindow("The Square", 640, 480, 0);
    renderer = SDL_CreateRenderer(window, NULL);
    if (window == NULL || renderer == NULL) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Could not create window: %s\n", SDL_GetError());
        return 1;
    }

    L = luaL_newstate();
    luaL_openlibs(L);
    lua_register(L, "rect", lua_rect);
    lua_register(L, "text", lua_text);
    lua_register(L, "key",  lua_key);
    lua_register(L, "quit", lua_quit);

    if (luaL_dofile(L, "game.lua") != LUA_OK) {
        fprintf(stderr, "%s\n", lua_tostring(L, -1));
        lua_close(L);
        SDL_Quit();
        return 1;
    }

    last = SDL_GetTicks();

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(step, 0, 1);
#else
    while (running) {
        step();
        SDL_Delay(16);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    lua_close(L);
    SDL_Quit();
#endif
    return 0;
}
