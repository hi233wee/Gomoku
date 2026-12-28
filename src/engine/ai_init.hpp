#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/eval.hpp"
#include "engine/hash.hpp"
#include "engine/threat_bmp.hpp"

#include <bit>
#include <cstring>


namespace _ai_
{

// 线及其坐标映射初始化 (初始化用)
inline void init_lines()
{
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
            for (ui8 d = 0; d < 4; ++d)
            {
                ui8 id = 0, pos = 0;
                switch (d)
                {
                case 0:
                    id = cast_<ui8>(y);
                    pos = cast_<ui8>(x);
                    break;
                case 1:
                    id = SIZE + x;
                    pos = cast_<ui8>(y);
                    break;
                case 2:
                    id = 3 * SIZE - 1 + x - y;
                    pos = cast_<ui8>(std::min<i16>(x, y));
                    break;
                case 3:
                    id = 4 * SIZE - 1 + x + y;
                    pos = cast_<ui8>(std::min<i16>(x, SIZE - 1 - y));
                    break;
                }
                g_line_pos[d][y * SIZE + x] = { id, pos };
            }

    for (ui8 id = 0; id < SIZE * 6 - 2; ++id)
    {
        g_line[0][id] = g_line[1][id] = 0xAAAAAAAAAAAAAAAAull; // A = 1010
    }
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
        {
            line_del(x, y);

            ui8 c = bit_at(x, y);
            if (c == 2) { continue; }

            line_put(x, y, c);
        }
}


// 有子点打分 (初始化用)
inline i64 eval_point(i16 x, i16 y, ui8 me)
{
    if (bit_at(x, y) != me) { return 0; }

    for (ui8 d = 0; d < 4; ++d)
    {
        point_levels[y * SIZE + x][d] = line_level(x, y, d, me);
    }

    return point_val[y * SIZE + x] = combo_score(point_levels[y * SIZE + x]);
}


// 空点打分 (初始化用)
inline void eval_empty(i16 x, i16 y)
{
    if (bit_at(x, y) != 2) { return; }

    for (ui8 d = 0; d < 4; ++d)
    {
        empty_levels[0][y * SIZE + x][d] = line_level(x, y, d, 0);
        empty_levels[1][y * SIZE + x][d] = line_level(x, y, d, 1);
    }

    empty_val[0][y * SIZE + x] = combo_score(empty_levels[0][y * SIZE + x]);
    empty_val[1][y * SIZE + x] = combo_score(empty_levels[1][y * SIZE + x]);
}


// 局面估值 (初始化用)
inline void eval_board()
{
    init_lines();
    board_val[0] = board_val[1] = 0;
    sum_empty[0] = sum_empty[1] = 0;

    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
        {
            for (i16 d = 0; d < 4; ++d) // 全清了不烧心
            {
                point_levels[y * SIZE + x][d] = LV_NONE;
                empty_levels[0][y * SIZE + x][d] = LV_NONE;
                empty_levels[1][y * SIZE + x][d] = LV_NONE;
            }
            point_val[y * SIZE + x] = 0;
            empty_val[0][y * SIZE + x] = 0;
            empty_val[1][y * SIZE + x] = 0;

            ui8 c = bit_at(x, y);
            if (c == 2)
            {
                eval_empty(x, y);
                sum_empty[0] += empty_val[0][y * SIZE + x];
                sum_empty[1] += empty_val[1][y * SIZE + x];
                continue;
            }

            board_val[c] += eval_point(x, y, c);
            // 直接相加, 后面增量维护会好一点 (谁叫我要用组合分)
        }
}


// 重建威胁位图 (初始化用)
inline void tbmp_rebuild()
{
    std::memset(g_tbmp, 0, sizeof(g_tbmp));
    std::memset(g_tcnt, 0, sizeof(g_tcnt));

    for (i16 y = 0; y < SIZE; ++y)
    {
        ui64 bits = ~(board[y] | (board[y] >> 1)) & 0x5555555555555555ull & LOW; // 5 = 0101
        while (bits)
        {
            i16 x = std::countr_zero(bits) >> 1;
            bits &= bits - 1;
            ui16 place = y * SIZE + x;

            tbmp_fix(x, y, 0, 0, tbmp_mask(empty_val[0][place]));
            tbmp_fix(x, y, 1, 0, tbmp_mask(empty_val[1][place]));
        }
    }
}


// 局面哈希 (初始化用)
inline void hash_board()
{
    g_key = 0;
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
        {
            ui8 c = bit_at(x, y);
            if (c != 2) { g_key ^= g_z.v[c][y * SIZE + x]; }
        }
}

}   // namespace _ai_
