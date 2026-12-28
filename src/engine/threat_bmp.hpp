#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"

#include <bit>


namespace _ai_
{

enum Threat : ui8
{
    TK_4 = 0,   // 4
    TK_O3O3,    // O3O3, S4O3
    TK_O4,      // O4, S4S4
    TK_5        // 5
};

constexpr ui8 TBMP_SIZE = 4;            // tbmp 开的大小
inline ui64 g_tbmp[TBMP_SIZE][SIZE];    // 威胁位图, 存法同 board
inline ui16 g_tcnt[2][TBMP_SIZE];       // 各威胁计数
// 0~3 分别存 TK_4, TK_O3O3, TK_O4, TK_5 的计数


// 位图掩码 ( bit 0-3 对应 TK_4, TK_O3O3, TK_O4, TK_5)
inline ui8 tbmp_mask(i64 s)
{   if (s >= S_5   ) { return 8; }  // 5       -> TK_5
    if (s >= S_O4  ) { return 5; }  // O4/S4S4 -> TK_O4   | TK_4
    if (s >= S_S4O3) { return 3; }  // S4O3    -> TK_O3O3 | TK_4
    if (s >= S_O3O3) { return 2; }  // O3O3    -> TK_O3O3
    if (s >= S_S4  ) { return 1; }  // 4       -> TK_4
    return 0;
}


// 删点 (两色位图与计数)
inline void tbmp_del(i16 x, i16 y)
{
    x <<= 1;
    ui64 m = ~(3ull << x);
    ui64 b0 = 1ull << x;
    ui64 b1 = 2ull << x;
    for (ui8 t = 0; t < TBMP_SIZE; ++t)
    {
        if (g_tbmp[t][y] & b0) { --g_tcnt[0][t]; }
        if (g_tbmp[t][y] & b1) { --g_tcnt[1][t]; }
        g_tbmp[t][y] &= m;
    }
}


// 更新点 (x, y, 颜色, 旧/新掩码, 只改发生变化的位图)
inline void tbmp_fix(i16 x, i16 y, ui8 me, ui8 ok, ui8 nk)
{
    ui8 clr = ok & ~nk;
    ui8 set = nk & ~ok;
    ui64 m = 1ull << (x << 1 | me);
    ui64 nm = ~m;   // 不会突然变成另一种颜色
    if (clr & 1) { g_tbmp[0][y] &= nm; --g_tcnt[me][0]; }
    if (clr & 2) { g_tbmp[1][y] &= nm; --g_tcnt[me][1]; }
    if (clr & 4) { g_tbmp[2][y] &= nm; --g_tcnt[me][2]; }
    if (clr & 8) { g_tbmp[3][y] &= nm; --g_tcnt[me][3]; }
    if (set & 1) { g_tbmp[0][y] |= m;  ++g_tcnt[me][0]; }
    if (set & 2) { g_tbmp[1][y] |= m;  ++g_tcnt[me][1]; }
    if (set & 4) { g_tbmp[2][y] |= m;  ++g_tcnt[me][2]; }
    if (set & 8) { g_tbmp[3][y] |= m;  ++g_tcnt[me][3]; }
}


// 取该颜色第一个该威胁点 (x, y)
inline bool tbmp_first(Threat t, i16 &x, i16 &y, ui8 me)
{
    ui64 m = 0x5555555555555555ull << me;
    for (i16 ry = 0; ry < SIZE; ++ry)
    {
        ui64 bits = g_tbmp[t][ry] & m;
        if (bits)
        {
            x = std::countr_zero(bits) >> 1;
            y = ry;
            return true;
        }
    }
    return false;
}

}   // namespace _ai_