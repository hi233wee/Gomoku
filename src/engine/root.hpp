#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/ai_init.hpp"
#include "engine/incr.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"
#include "engine/search.hpp"
#include "engine/qs.hpp"
#include "engine/tick.hpp"
#include "engine/tt.hpp"

#include <algorithm>


namespace _ai_
{

// 初始化
inline void ai_init()
{
    timer_start(g_think_ms);

    g_last_depth = 0;
    g_last_score = 0;
    g_last_ms    = 0;

    if (g_clear_tt_each_move) { tt_clear(); }
    ++g_tt_gen;
    // 关于清不清 tt :
    // 通过实践证明, 就是因为之前叶子返回静态估值, 不同深度下分数准确性不保证
    // 有 qs 明显改善
    // 还有一个问题:
    // 不同条件下窗口不同, tt 标签可能失效

    eval_board();
    hash_board();
    tbmp_rebuild();
    //move_rebuild();
}


// 设置搜索参数
inline void set_arg(ui8 d)
{
    qs_depth = std::max<ui8>(7, (d >> 1) | 1); // 非常神秘
}


// 最佳手优先
inline void put_first(Node &nd, ci16 n)
{
    if (TTEntry *entry = tt_probe(g_key))   // 查表
    {
        nd.tt.x = entry->mx;
        nd.tt.y = entry->my;
        if (bit_at(nd.tt.x, nd.tt.y) != 2) { return; }

        for (i16 i = 0; i < n; ++i)
        {
            if (nd.list[i].x == nd.tt.x && nd.list[i].y == nd.tt.y)
            {
                for (; i > 0; --i) { std::swap(nd.list[i], nd.list[i - 1]); }
                return;
            }
        }
        for (i16 i = n; i > 0; --i)
        {
            std::swap(nd.list[i], nd.list[i - 1]);
        }
        nd.list[0] = nd.tt;
    }
}


// 返回根节点选出的手
inline Move root(cui8 me)
{
    SearchScope const scope;
    ai_init();

    Node &nd = node[0]; // 0 没人用, 就顺便了

    MoveMsg msg0 = gen_moves(me, MAX_DEPTH, nd.list);
    if (msg0.win || msg0.lose)
    {
        find_move(me, nd.list[0]);
        update_last(1, msg0.win ? INF - g_step_count : -INF + g_step_count, elapsed_time());
        return nd.list[0];
    }
    if (msg0.n <= 0)
    {
        update_last(0, board_val[me] - board_val[me ^ 1], elapsed_time());
        return { -1, -1 };
    }

    for (ui8 d = 2; d <= MAX_DEPTH; d += 2) // 迭代加深方便控时
    {
        set_arg(d);

        i16 n = std::min<i16>(msg0.n, d + ui8log2(d));

        put_first(nd, n);

        i16 tmpi = 0;
        i64 tmpv = -INF - g_step_count;

        for (i16 i = 0; i < n && intime(); ++i)
        {
            Node &ch = node[d - 1];
            ch.alpha = -INF - g_step_count;
            ch.beta = -tmpv;

            do_move(nd.list[i].x, nd.list[i].y, me);

            i64 v = -negamax(ch, me ^ 1, d - 1);
            if (v > tmpv) { tmpv = v; tmpi = i; }

            undo_move(nd.list[i].x, nd.list[i].y, me);
        }
        if (!intime()) { break; } // 这里不调 tick()

        std::swap(nd.list[0], nd.list[tmpi]);

        tt_store(TTEntry{ g_key, tmpv, nd.list[0].x, nd.list[0].y, g_tt_gen, d, TT_EXACT });

        update_last(d, tmpv, elapsed_time());
    }

    update_last(g_last_depth, g_last_score, elapsed_time());
    return nd.list[0]; // 最佳都被换到 0
}

}
// -------我试了很多, 发现-------
// 
// killer, history: 正确性太低, 白吃搜索
// 
// qstt: 目前 qs 很快, tt 费时, qs 作为叶子节点多
//     如果存 tt 会反复覆盖
//     如果不存, 命中率太低
// 
// VCF / 根层扫雷: 相当于一半的 qs (目前 qs 只搜冲四)
//     目前用专门轻增量也没什么用
// 
// 强制手延长: 节点太多了, 不如靠 qs 延长 (目前 qs 只搜冲四)
//     但低预算下(100ms)能保证搜索深度, 高预算无用
//     不加限制就会炸
// 
// 期望窗口: 神秘, 没什么用
// 
// LMP: 比较激进, 有好有坏
// 
// RFP: 懒得测了, S_S4 * depth 的阈值没有触发过
//
// 实时判断攻守偏向: 没找到好方法

// 待办: