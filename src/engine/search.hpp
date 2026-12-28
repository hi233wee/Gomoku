#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/qs.hpp"
#include "engine/tick.hpp"
#include "engine/tt.hpp"
#include "engine/incr.hpp"

#include <algorithm>


namespace _ai_
{

// 封装搜索上下文
struct Node
{
    struct Best // 最佳点
    {
        i64 score = -INF;
        i16 x = 0;
        i16 y = 0;
        /*
        Best() = default;
        Best(ui8 ply) : score(-INF - ply) {}
        Best(const Best& o) : score(o.score), x(o.x), y(o.y) {}
        Best(Best&& o) : score(o.score), x(o.x), y(o.y) {}*/
    };
    Best best;
    i64  alpha = -INF;
    i64  beta = INF;
    Move tt;                // 置换表给的手
    Move list[SIZE * SIZE]; // 生成的手
    // Node() = default;
    // Node(ui8 ply) : best(ply) {}
};
// 搜索上下文
inline Node node[MAX_DEPTH + 7];


inline i64 negamax(Node &nd, ui8 me, ui8 depth);

// 搜一手
inline void search_move(Node &nd, ui8 me, ui8 depth, ui8 red,
    bool &pvs, bool &cut, bool &bigger, i16 x, i16 y)
{
    if (bit_at(x, y) != 2) { return; }

    i64 v;

    ui8 cd = depth - 1;
    if (red >= cd) { red = cd > 1 ? cd - 1 : 0; }   // 保证 sd >= 1
    ui8 sd = cd - red;  // LMR, 减深

    do_move(x, y, me);

    if (!pvs)   // PVS, 第一手全窗, 第一手 red == 0
    {
        Node &ch = node[sd];
        ch.alpha = -nd.beta;
        ch.beta = -nd.alpha;
        v = -negamax(ch, me ^ 1, sd);
        pvs = true;
    }
    else    // 之后空窗
    {
        Node &ch = node[sd];
        ch.alpha = -nd.alpha - 1;
        ch.beta = -nd.alpha;
        v = -negamax(ch, me ^ 1, sd);

        if (v > nd.alpha && v < nd.beta)
        {
            Node &ch2 = node[cd];
            ch2.alpha = -nd.beta;
            ch2.beta = -nd.alpha;
            v = -negamax(ch2, me ^ 1, cd);  // 全窗全深
        }
    }

    undo_move(x, y, me);

    if (v > nd.best.score)
    {
        nd.best = { v, x, y };
    }
    if (v > nd.alpha)
    {
        nd.alpha = v;
        bigger = true;
    }
    if (nd.alpha >= nd.beta) { cut = true; }
}


// tt表手优先 // 深度够直接用它的分
inline bool put_first(Node &nd, ui8 me, ui8 depth,
    bool &pvs, bool &cut, bool &bigger)
{
    TTEntry *entry = tt_probe(g_key);

    if (!entry)
    {
        nd.tt = { -1,-1 };
        return false;
    }
    if (bit_at(entry->mx, entry->my) != 2)
    {
        nd.tt = { -1,-1 };
        return false;
    }

    nd.tt = { entry->mx, entry->my };

    if (entry->depth >= depth)
    {
        if (entry->flag == TT_EXACT)
        {
            nd.best = { entry->score, entry->mx, entry->my };
            return true;
        }
        if (entry->flag == TT_LOWER) { nd.alpha = std::max(nd.alpha, entry->score); }
        if (entry->flag == TT_UPPER) { nd.beta  = std::min(nd.beta , entry->score); }
        if (nd.alpha >= nd.beta)
        {
            nd.best = { entry->score, entry->mx, entry->my };
            return true;
        }
    }

    search_move(nd, me, depth, 0, pvs, cut, bigger, entry->mx, entry->my);
    pvs = true;

    return cut;
}


// 极大极小搜索, 以 me 的视角
inline i64 negamax(Node &nd, ui8 me, ui8 depth)
{
    if (depth == 1)
    {
        QS_Node &ch = qs_node[qs_depth];
        ch.alpha = nd.alpha;
        ch.beta = nd.beta;
        return qs_score(ch, me, qs_depth);
    }

    if (tick()) { return board_val[me] - board_val[me ^ 1]; }

    MoveMsg msg = gen_moves(me, depth + ui8log2(depth), nd.list);
    if (msg.win) { return INF - g_step_count; }
    if (msg.lose) { return -INF + g_step_count; }
    if (msg.n <= 0) { return board_val[me] - board_val[me ^ 1]; }

    bool pvs = false;       // 搜过全窗
    bool cut = false;       // 剪枝了
    bool bigger = false;    // 涨过 alpha
    nd.best = { -INF - g_step_count, 0, 0 };

    if (put_first(nd, me, depth, pvs, cut, bigger)) { return nd.best.score; }

    for (i16 i = 0; i < msg.n; ++i)
    {
        if (nd.list[i].x == nd.tt.x && nd.list[i].y == nd.tt.y) { continue; }

        ui8 red = 0;
        if (depth >= 3 && i >= 3 && !g_tcnt[me][TK_4])  // 可以试试不同策略
        {
            red = 1 + (i >= 6 ? 1 : 0);
        }

        search_move(nd, me, depth, red, pvs, cut, bigger, nd.list[i].x, nd.list[i].y);

        if (cut) { break; }
    }
    if (!intime()) { return nd.best.score; }

    // best.score <= alpha: 搜完得到上界, 子节点剪枝会返回 -alpha 的值
    //                 又因为会改 alpha, 所以用 nobigger
    // best.score >=  beta: 剪枝了, 得到下界
    // alpha < best.score < beta: 搜完得到精确值
    tt_store(TTEntry{ g_key, nd.best.score, nd.best.x, nd.best.y, g_tt_gen, depth,
        bigger ? (nd.best.score >= nd.beta ? TT_LOWER : TT_EXACT) : TT_UPPER });

    return nd.best.score;
}

}   // namespace _ai_