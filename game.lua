-- game.lua — The Square: платформо-независимая игровая логика.
-- Ядро (game.c) даёт функции rect, text, key, quit
-- и каждый кадр вызывает update(dt) и draw().

--------------------------------------------------------------------
-- Представление: сетка 6x6, окно 640x480
--------------------------------------------------------------------
CELL = 58
GAP  = 8
OX   = 140
OY   = 24
STEP = CELL + GAP

PALETTE = { B = "blue", G = "green", W = "white", R = "red" }

-- Эталонный квадрат (цель) — вид на скриншоте собранной игры
TARGET = {
    { "B", "B", "B", "G", "W", "W" },
    { "B", "B", "B", "W", "G", "W" },
    { "B", "B", "B", "G", "W", "G" },
    { "W", "G", "G", "R", "R", "R" },
    { "W", "G", "W", "R", "R", "R" },
    { "W", "G", "G", "R", "R", "R" },
}

--------------------------------------------------------------------
-- Чистая логика (тестируется без движка)
--------------------------------------------------------------------

function copy_grid (g)
    local n = {}
    for r = 1, 6 do
        n[r] = {}
        for c = 1, 6 do
            n[r][c] = g[r][c]
        end
    end
    return n
end

function same_grid (a, b)
    for r = 1, 6 do
        for c = 1, 6 do
            if a[r][c] ~= b[r][c] then
                return false
            end
        end
    end
    return true
end

-- Сдвиг строки r вправо по кругу
function shift_row (g, r)
    local n = copy_grid(g)
    n[r][1] = g[r][6]
    for c = 2, 6 do
        n[r][c] = g[r][c - 1]
    end
    return n
end

-- Сдвиг строки r влево по кругу
function shift_row_left (g, r)
    local n = copy_grid(g)
    n[r][6] = g[r][1]
    for c = 1, 5 do
        n[r][c] = g[r][c + 1]
    end
    return n
end

-- Сдвиг столбца c вниз по кругу
function shift_col (g, c)
    local n = copy_grid(g)
    n[1][c] = g[6][c]
    for r = 2, 6 do
        n[r][c] = g[r - 1][c]
    end
    return n
end

-- Сдвиг столбца c вверх по кругу
function shift_col_up (g, c)
    local n = copy_grid(g)
    n[6][c] = g[1][c]
    for r = 1, 5 do
        n[r][c] = g[r + 1][c]
    end
    return n
end

-- Команда: "1".."6" — строка, "A".."F" — столбец.
-- dir = 1 — вправо/вниз, dir = -1 — влево/вверх.
-- Возвращает новую сетку и признак того, что команда распознана.
function apply_command (g, cmd, dir)
    dir = dir or 1
    if type(cmd) ~= "string" or #cmd ~= 1 then
        return g, false
    end
    local ch = string.upper(cmd)
    local code = string.byte(ch)
    if code >= string.byte("1") and code <= string.byte("6") then
        local r = code - string.byte("0")
        if dir < 0 then
            return shift_row_left(g, r), true
        end
        return shift_row(g, r), true
    end
    if code >= string.byte("A") and code <= string.byte("F") then
        local c = code - string.byte("A") + 1
        if dir < 0 then
            return shift_col_up(g, c), true
        end
        return shift_col(g, c), true
    end
    return g, false
end

function is_solved (g)
    return same_grid(g, TARGET)
end

-- Скрамбл теми же сдвигами => всегда решаем; повтор до не-решённого состояния
function scramble (g, steps)
    local n = g
    repeat
        for i = 1, steps do
            if math.random(2) == 1 then
                n = shift_row(n, math.random(6))
            else
                n = shift_col(n, math.random(6))
            end
        end
    until not is_solved(n)
    return n
end

--------------------------------------------------------------------
-- Состояние игры
--------------------------------------------------------------------
math.randomseed()
grid       = scramble(copy_grid(TARGET), 120)
moves      = 0
solved     = false
help       = false
showTarget = false

local prevKeys = {}

-- Клавиша срабатывает один раз (край фронта нажатия)
local function tap (name)
    local now = key(name) and true or false
    local was = prevKeys[name] == true
    prevKeys[name] = now
    return now and not was
end

--------------------------------------------------------------------
-- update: вызывается ядром каждый кадр
--------------------------------------------------------------------
function update (dt)
    showTarget = key("Space")

    if tap("H") or tap("Slash") then
        help = not help
    end
    if tap("Q") then
        quit()
        return
    end
    if tap("S") then
        grid   = scramble(copy_grid(TARGET), 120)
        moves  = 0
        solved = false
        help   = false
    end

    if not help and not solved then
        local dir = 1
        if key("Left Shift") then
            dir = -1
        end
        for i = 1, 6 do
            if tap(tostring(i)) then
                grid  = apply_command(grid, tostring(i), dir)
                moves = moves + 1
            end
        end
        for c = 1, 6 do
            local name = string.char(64 + c)   -- "A".."F"
            if tap(name) then
                grid  = apply_command(grid, name, dir)
                moves = moves + 1
            end
        end
    end

    solved = is_solved(grid)
end

--------------------------------------------------------------------
-- draw: вызывается ядром каждый кадр после update
--------------------------------------------------------------------
local function draw_grid (g)
    for r = 1, 6 do
        for c = 1, 6 do
            local x = OX + (c - 1) * STEP
            local y = OY + (r - 1) * STEP
            rect(x, y, CELL, CELL, PALETTE[g[r][c]])
        end
    end
end

local function draw_labels ()
    for r = 1, 6 do
        text(96, OY + (r - 1) * STEP + 24, r .. " ->")
    end
    for c = 1, 6 do
        text(OX + (c - 1) * STEP + 26, OY + 6 * STEP + 10, string.char(64 + c))
    end
    text(60, OY + 6 * STEP + 10, "<->")
    text(OX + 6 * STEP + 4, OY + 6 * STEP + 10, "<->")
end

local function draw_prompt ()
    text(16, 456, "Enter command (or ?)")
    text(430, 456, "(" .. moves .. " moves)")
end

function draw_help ()
    text(16, 250, "Hit space bar to see square")
    text(16, 272, "?:      for help")
    text(16, 294, "s:      to scramble square again")
    text(16, 316, "q:      to quit")
    text(16, 338, "1..6:   shift row right  (Shift: left)")
    text(16, 360, "A..F:   shift column down (Shift: up)")
    text(16, 382, "Move the rows and columns to restore")
    text(16, 404, "the original square.")
    draw_prompt()
end

function draw ()
    if help then
        draw_help()
        return
    end

    draw_grid(showTarget and TARGET or grid)
    draw_labels()

    if showTarget then
        text(200, 434, "Target square (hold Space)")
    end
    if solved then
        rect(130, 2, 380, 26, "white")
        text(150, 8, "SQUARE RESTORED!  s = new game", "black")
    end
    draw_prompt()
end
