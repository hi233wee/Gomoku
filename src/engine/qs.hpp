#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/gen_moves.hpp"
#include "engine/tick.hpp"
#include "engine/incr.hpp"

#include <bit>


namespace _ai_
{
constexpr ui8 QS_MOVE_LIMIT = 1 << 6;

struct QS_Node
{
    i64 alpha = 0;
    i64 beta = 0;
    i64 best = 0;
    Move list[QS_MOVE_LIMIT];
};
inline QS_Node qs_node[MAX_DEPTH + 7];

inline ui8 qs_depth = 0;

inline i64 qs_score(QS_Node &nd, ui8 me, ui8 d)
{
    if (d == 0) { return board_val[me] - (board_val[me ^ 1] + (board_val[me ^ 1] >> 3))
        + ((sum_empty[me] - sum_empty[me ^ 1]) >> 2); }
    // 加权是因为最后一手是对面下的, 目前这个权最好

    if (tick()) { return board_val[me] - board_val[me ^ 1]; }

    if (g_tcnt[me][TK_5]) { return INF - g_step_count; }
    if (g_tcnt[me ^ 1][TK_5] >= 2) { return -INF + g_step_count; }

    if (tbmp_first(TK_5, nd.list[0].x, nd.list[0].y, me ^ 1))
    {
        do_move(nd.list[0].x, nd.list[0].y, me);

        QS_Node &ch = qs_node[d - 1];
        ch.alpha = -nd.beta;
        ch.beta = -nd.alpha;

        i64 v = -qs_score(ch, me ^ 1, d - 1);

        undo_move(nd.list[0].x, nd.list[0].y, me);

        return v;
    }

    if (g_tcnt[me][TK_O4]) { return INF - g_step_count; }
    if (g_tcnt[me][TK_O3O3] && !g_tcnt[me ^ 1][TK_4]) { return INF - g_step_count; }

    ui64 m = 0x5555555555555555ull << me;
    i16 n = 0;

    for (i16 y = 0; y < SIZE; ++y)
    {
        ui64 bits = g_tbmp[TK_4][y] & m;
        while (bits)
        {
            i16 x = std::countr_zero(bits) >> 1;
            bits &= bits - 1;
            if (n < QS_MOVE_LIMIT) { nd.list[n++] = { x, y }; }
        }
    }
    // 神秘 qs 只搜自己冲四更好

    nd.best = board_val[me] - board_val[me ^ 1];    // 不继续的选择
    if (nd.best >= nd.beta) { return nd.best; }
    if (nd.best > nd.alpha) { nd.alpha = nd.best; }
    // stand-pat // 没有正确性保证, 但可以减少 qs 节点

    for (i16 i = 0; i < n; ++i)
    {
        do_move(nd.list[i].x, nd.list[i].y, me);

        QS_Node &ch = qs_node[d - 1];
        ch.alpha = -nd.beta;
        ch.beta = -nd.alpha;

        i64 v = -qs_score(ch, me ^ 1, d - 1);

        undo_move(nd.list[i].x, nd.list[i].y, me);

        if (v > nd.best) { nd.best = v; }
        if (nd.best > nd.alpha) { nd.alpha = nd.best; }
        if (nd.alpha >= nd.beta) { break; }
    }
    return nd.best;
}

}   // namespace _ai_

/*
淘汰的写法

if (tbmp_any(me ^ 1, TK_O4))
    {
        for (i16 y = 0; y < SIZE; ++y)
        {
            ui64 bits = g_tbmp[me][TK_4][y] | g_tbmp[me ^ 1][TK_4][y];
            while (bits)
            {
                i16 x = std::countr_zero(bits);
                bits &= bits - 1;

                if (n < QS_MOVE_LIMIT)
                {
                    nd.list[n++] = { x, y };
                }
            }
        }
    }
    else if (tbmp_any(me, TK_O3O3) || tbmp_any(me, TK_4))
    {
        for (i16 y = 0; y < SIZE; ++y)
        {
            ui64 bits = g_tbmp[me][TK_O3O3][y] | g_tbmp[me][TK_4][y];
            while (bits)
            {
                i16 x = std::countr_zero(bits);
                bits &= bits - 1;

                if (n < QS_MOVE_LIMIT)
                {
                    nd.list[n++] = { x, y };
                }
            }
        }
    }
    else
    {
        for (i16 y = 0; y < SIZE; ++y)
        {
            ui64 bits = g_tbmp[me ^ 1][TK_O3O3][y] | g_tbmp[me ^ 1][TK_4][y];
            while (bits)
            {
                i16 x = std::countr_zero(bits);
                bits &= bits - 1;

                if (n < QS_MOVE_LIMIT)
                {
                    nd.list[n++] = { x, y };
                }
            }
        }
    }
*/