#pragma once

#include <iostream>

#include "GLOBAL.hpp"
#include "point_score.hpp"


// 局面估值
inline void eval_board(ui8 me)
{
    board_val[1] = board_val[2] = 0;

    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
        {
            ui8 c = bit_at(x, y);
            if (c == 2) continue;

            board_val[c] += eval_point(x, y, c);
            // 因为我要判组合, 不用经典算法
        }
}


// 线点值更新
inline void update_line(i16 x, i16 y, ui8 d, ui8 me)
{
    i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
    ui8 windows[17] = { 0 };    // 同 point, 这里要更新所有受影响的点
    ui8 bad = 0, cnt = 0;

    for (i16 p = -8; p <= 8; ++p)
    {
        ui8 c = cell_at(x + dx * p, y + dy * p, me);
        windows[p + 8] = c;

        if (p <= -3)
        {
            if (c == 2 && p > -8 && p < -3) { ++bad; }
            if (c == 1) { ++cnt; }
        }

        if (p >= -4 && p <= 4 && c == 1)
        {
            point_levels[d][x + dx * p + (y + dy * p) * SIZE] = LV_NONE;
        }
    }

    for (i16 i = 0; i < 12; ++i)
    {
        Level level = enlevel(windows + i, bad, cnt);

        for (i16 p = std::max(-4, i - 8); p <= 4 && p < i - 2; ++p)
        {
            if (windows[p + 8] != 1) { continue; }

            ui16 place = x + dx * p + (y + dy * p) * SIZE;
            point_levels[d][place] = std::max(point_levels[d][place], level);
        }   // 只更新受影响的

        if (i == 11) { break; }
        if (windows[i    ] == 1) { --cnt; }
        if (windows[i + 1] == 2) { --bad; }
        if (windows[i + 5] == 2) { ++bad; }
        if (windows[i + 6] == 1) { ++cnt; }
    }

    for (i16 p = -4; p <= 4; ++p)
    {
        if (windows[p + 8] != 1) { continue; }

        ui16 place = x + dx * p + (y + dy * p) * SIZE;
        Level L[4] = { point_levels[0][place],
                       point_levels[1][place],
                       point_levels[2][place],
                       point_levels[3][place] };

        board_val[me] -= point_val[place];
        point_val[place] = combo_score(L);
        board_val[me] += point_val[place];
    }
}


// 更新点及其影响
inline void update_point(i16 x, i16 y)
{
    for (ui8 d = 0; d < 4; ++d) // 受影响的只有其中的对应方向
    {
        update_line(x, y, d, 0);
        update_line(x, y, d, 1);
    }
    if (bit_at(x, y) != 2) { return; }
}