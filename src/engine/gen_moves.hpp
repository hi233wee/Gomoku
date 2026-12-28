#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/eval.hpp"
#include "engine/threat_bmp.hpp"

#include <bit>


namespace _ai_
{

// 返回信息
struct MoveMsg
{
    i16 n = 0;
    bool win = false;
    bool lose = false;
};


// 生成候选位图
inline void gen_cand(ui64 (&cand)[SIZE])
{
    for (i16 y = 0; y < SIZE; ++y)  // 生成一行掩码铺上去
    {
        ui64 occ = (board[y] | (board[y] >> 1)) & 0x5555555555555555ull; // 两色两位压到一位
        if (!occ) { continue; }
        ui64 m = (occ | (occ << 2) | (occ << 4) | (occ >> 2) | (occ >> 4)) & LOW;
        i16 y0 = (y > 2) ? (y - 2) : 0;
        i16 y1 = (y < SIZE - 3) ? (y + 2) : (SIZE - 1);
        for (i16 yy = y0; yy <= y1; ++yy) { cand[yy] |= m; }
        // 目前距离三的地方价值较低
    }
    for (i16 y = 0; y < SIZE; ++y)
    {
        cand[y] &= ~(board[y] | (board[y] >> 1)) & 0x5555555555555555u; // 5 = 0101
    }
}


// 插入候选 // 传入位图的两色都枚举
inline void insert_move(ui8 me, ui64 (&cand)[SIZE], i16 &n, cui16 limit, Move (&out)[SIZE * SIZE])
{
    static i64 score[SIZE * SIZE];

    for (i16 y = 0; y < SIZE; ++y)
    {
        ui64 bits = (cand[y] | (cand[y] >> 1)) & 0x5555555555555555ull; // 5 = 0101

        while (bits)
        {
            i16 x = std::countr_zero(bits) >> 1;
            bits &= bits - 1;

            i64 s = empty_val[me][y * SIZE + x]
                + empty_val[me ^ 1][y * SIZE + x] - (empty_val[me ^ 1][y * SIZE + x]>> 3);

            if (n == limit && s <= score[limit - 1]) { continue; }

            // 大部分 limit 小, 插排快
            i16 pos = n;
            if (n < limit) { ++n; }
            else { pos = limit - 1; }

            for (; pos > 0 && score[pos - 1] < s; --pos)
            {
                score[pos] = score[pos - 1];
                out[pos] = out[pos - 1];
            }
            score[pos] = s;
            out[pos] = { x, y };
        }
    }
}


// 候选点生成 // 必胜/必输直接返回
inline MoveMsg gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])
{
    if (limit <= 0) { return { 0, false, false }; }

    if (g_tcnt[me][TK_5]) { return { 1, true, false }; }
    if (g_tcnt[me ^ 1][TK_5] >= 2) { return { 1, false, true }; }

    if (tbmp_first(TK_5, out[0].x, out[0].y, me ^ 1)) { return { 1, false, false }; }

    if (g_tcnt[me][TK_O4]) { return { 1, true, false }; }
    if (g_tcnt[me][TK_O3O3] && !g_tcnt[me ^ 1][TK_4]) { return { 1, true, false }; }

    i16 n = 0;

    if (g_tcnt[me ^ 1][TK_O4])
    {
        insert_move(me, g_tbmp[TK_4], n, limit, out);
        return { n, false, false };
    }

    static ui64 cand[SIZE];
    memset(cand, 0, sizeof(cand));
    gen_cand(cand);

    insert_move(me, cand, n, limit, out);

    if (n == 0)
    {
        i16 cx = SIZE / 2, cy = SIZE / 2;
        if (bit_at(cx, cy) == 2)    // 空盘: 下天元
        {
            out[0] = { cx, cy };
            return { 1, false, false };
        }
        return { 0, false, false };
    }
    return { n, false, false };
}


// 找到必胜必输手
inline void find_move(ui8 me, Move &out)
{
    if (tbmp_first(TK_5, out.x, out.y, me)) { return; }
    if (g_tcnt[me ^ 1][TK_5] >= 2) { tbmp_first(TK_5, out.x, out.y, me ^ 1); return; }
    if (tbmp_first(TK_O4, out.x, out.y, me)) { return; }
    if (tbmp_first(TK_O3O3, out.x, out.y, me) && !g_tcnt[me ^ 1][TK_4]) { return; }
}

}   // namespace _ai_
// 还可以试: 智能判断留多少, 可以每层留固定比例, 再加根据搜索层数留比例
// 虽然觉得也是负优化


/* 现在的瓶颈不是 gen_cand, 改增量没用

// 候选位图
inline ui64 move_cand[SIZE];


// 删候选
inline void move_del(i16 x, i16 y)
{
    move_cand[y] &= ~(1ull << x);
}


// 添加候选 // 有分才加
inline void move_put(i16 x, i16 y, bool s)
{
    if (s) { move_cand[y] |= 1ull << x; }
}


// 更新候选 // 只要一方该空点有分就加
inline void move_fix(i16 x, i16 y, bool s)
{
    if (s) { move_cand[y] |= 1ull << x; }
    else { move_cand[y] &= ~(1ull << x); }
}


// 重建候选位图 (初始化用)
inline void move_rebuild()
{
    for (i16 y = 0; y < SIZE; ++y)
    {
        ui64 bits = ~(board[0][y] | board[1][y]) & ((1ull << SIZE) - 1);
        while (bits)
        {
            i16 x = std::countr_zero(bits);
            bits &= bits - 1;
            ui16 place = y * SIZE + x;

            move_fix(x, y, empty_val[0][place] || empty_val[1][place]);
        }
    }
}
*/