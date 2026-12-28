#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"

#include <algorithm>


namespace _ai_
{

struct LinePos { ui8 id = 0, pos = 0; };
inline LinePos g_line_pos[4][SIZE * SIZE];  // 线下标和窗起始位置
inline ui64 g_line[2][SIZE * 6 - 2];        // 两方视角, 每格 2bit, 线首 4 格守卫, 点在 pos + 4
// 压缩成 3 进制更慢


// 加点
inline void line_put(i16 x, i16 y, ui8 me)
{
    for (ui8 d = 0; d < 4; ++d)
    {
        LinePos lp = g_line_pos[d][y * SIZE + x];
        ui16 sh = (lp.pos + 4) << 1;
        g_line[0][lp.id] |= (me == 0 ? 1ull : 2ull) << sh;
        g_line[1][lp.id] |= (me == 1 ? 1ull : 2ull) << sh;
    }
}


// 删点
inline void line_del(i16 x, i16 y)
{
    for (ui8 d = 0; d < 4; ++d)
    {
        LinePos lp = g_line_pos[d][y * SIZE + x];
        ui64 m = ~(3ull << ((lp.pos + 4) << 1));
        g_line[0][lp.id] &= m;
        g_line[1][lp.id] &= m;
    }

}


// 去中心, 直接得下标
inline ui16 line_idx(ui32 line) { return (line & 0xFFu) | ((line >> 2) & 0xFF00u); }


// 9 格线窗判型
struct EnlevelSolver
{
    // 下一子最多影响 ±4 的子, 懒得写证明了

    inline static ui8 memo[1 << 16];  // 按 line_idx 存, 0xFF 为还没算

    EnlevelSolver() { std::fill_n(memo, 1 << 16, 0xFF); }


    // 取一格
    ui8 cell(ui32 line, i16 i) { return (line >> (i << 1)) & 3u; }


    // 补一子 / 堵一子
    ui32 eput(ui32 line, i16 i) { return line | (1u << (i << 1)); }
    ui32 eblk(ui32 line, i16 i) { return line | (2u << (i << 1)); }


    // 是否已成五
    bool five(ui32 line)
    {
        i16 n = 0;
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) == 1) { if (++n >= 5) { return true; } }
            else { n = 0; }
        }
        return false;
    }


    // 能否再补一子成四
    bool can_four(ui32 line)
    {
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) != 0) { continue; }
            Level lv = calc(eput(line, i));
            if (lv >= LV_S4) { return true; }
        }
        return false;
    }


    // 活三: 连 = 堵任意空点后仍能冲四
    //       跳 = 存在堵点后不能冲四
    bool is_lian3(ui32 line)
    {
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) != 0) { continue; }
            if (!can_four(eblk(line, i))) { return false; }
        }
        return true;
    }


    // 能否再补一子成眠三
    bool can_s3(ui32 line)
    {
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) != 0) { continue; }
            if (calc(eput(line, i)) >= LV_S3) { return true; }
        }
        return false;
    }


    // 活二: 连 = 堵任意空点后仍能成三
    //       跳1 = 存在堵点后无法成眠三
    //       跳2 = 补一点最多成连活三
    bool is_lian2(ui32 line)
    {
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) != 0) { continue; }
            if (!can_s3(eblk(line, i))) { return false; }
        }
        return true;
    }


    // 计算 (补点递归 + 记忆化)
    Level calc(ui32 line)
    {
        ui16 idx = line_idx(line);
        if (memo[idx] != 0xFF) { return cast_<Level>(memo[idx]); }

        if (five(line)) { memo[idx] = LV_5; return LV_5; }

        Level res = LV_NONE;
        Level ch[9] = {};
        ui8 n = 0;
        for (i16 i = 0; i < 9; ++i)
        {
            if (cell(line, i) == 0) { ch[n++] = calc(eput(line, i)); }
        }

        ui8 n5 = 0;
        bool o4 = false, s4 = false, co3 = false, jo3 = false;
        for (ui8 i = 0; i < n; ++i)
        {
            if (ch[i] == LV_5) { ++n5; }
            else if (ch[i] == LV_O4)  {  o4 = true; }
            else if (ch[i] == LV_S4)  {  s4 = true; }
            else if (ch[i] == LV_CO3) { co3 = true; }
            else if (ch[i] == LV_JO3) { jo3 = true; }
        }

        if (n5 >= 2)  { res = LV_O4; }
        else if (n5)  { res = LV_S4; }
        else if (o4)  { res = is_lian3(line) ? LV_CO3 : LV_JO3; }
        else if (s4)  { res = LV_S3; }
        else if (co3) { res = is_lian2(line) ? LV_CO2 : LV_JO2; }
        else if (jo3) { res = LV_JJO2; }
        
        memo[idx] = res;
        return res;
    }
};

//  9 格窗口到线型的表
struct EnlevelTable
{
    Level v[1 << 16] = {};

    EnlevelTable()
    {
        static EnlevelSolver solver;
        for (ui32 idx = 0; idx < (1 << 16); ++idx)
        {
            ui32 line = idx;
            for (ui64 i = 0; i < 8; ++i)
            {
                if ((line >> (i << 1)) & 2u) { line &= ~(1u << (i << 1)); }
            }
            line = (line & 0xFFu) | (1u << 8) | ((line & 0xFF00u) << 2); // 中心 = 1

            v[idx] = solver.calc(line);
        }
    }
};
inline EnlevelTable g_enlevel;  // 天哪, 编译步数太多, 只能运行时初始化了 (虽然不掉速)

//  9 格线窗判型, 返回中心点的 (中心为 1)
inline Level enlevel(ui32 line)
{
    return g_enlevel.v[line_idx(line)];
}


// 四个方向最大等级
inline constexpr Level max_level(const Level (&L)[4])
{
    return std::max(std::max(L[0], L[1]), std::max(L[2], L[3]));
}


// 判断这条线属于什么型 (中心 xy 置 me)
inline Level line_level(i16 x, i16 y, ui8 d, ui8 me)
{
    LinePos lp = g_line_pos[d][y * SIZE + x];
    return g_enlevel.v[line_idx(cast_<ui32>(g_line[me][lp.id] >> (lp.pos << 1)))];
}


// 四个方向组合分 (编译期版)
inline constexpr i64 combo_score_calc(const Level (&L)[4])
{
    i16 n4s = 0, n4o = 0, n3o = 0, n3c = 0, n3s = 0, n2o = 0, n2c = 0, n2j = 0;

    for (i16 d = 0; d < 4; ++d)
    {
        switch (L[d])
        {
        case LV_5:    return S_5;   // 注意看
        case LV_O4:   ++n4s; ++n4o; break;
        case LV_S4:   ++n4s; break;
        case LV_CO3:  ++n3o; ++n3c; break;
        case LV_JO3:  ++n3o; break;
        case LV_S3:   ++n3s; break;
        case LV_CO2:  ++n2o; ++n2c; break;
        case LV_JO2:  ++n2o; ++n2j; break;
        case LV_JJO2: ++n2o; break;
        default:     break;
        }
    }

    if (n4o >= 1)             { return S_O4  ; }    // 活四
    if (n4s >= 2)             { return S_S4S4; }    // 双眠四
    if (n4s >= 1 && n3o >= 1) { return S_S4O3; }    // 眠四活三
    if (n3o >= 2)             { return S_O3O3; }    // 双活三
    if (n4s >= 1 && n3s >= 1) { return S_S4S3; }    // 眠四眠三
    if (n4s >= 1 && n2o >= 1) { return S_S4O2; }    // 眠四活二
    if (n4s >= 1)             { return S_S4  ; }    // 冲 (眠)四
    if (n3o >= 1 && n3s >= 1) { return S_O3S3; }    // 活三眠三
    if (n3o >= 1 && n2o >= 1) { return S_O3O2; }    // 活三活二
    if (n3c >= 1)             { return S_CO3 ; }    // 连活三
    if (n3o >= 1)             { return S_JO3 ; }    // 跳活三
    if (n3s >= 2)             { return S_S3S3; }    // 双眠三
    if (n3s >= 1 && n2o >= 1) { return S_S3O2; }    // 眠三活二
    if (n3s >= 1)             { return S_S3  ; }    // 眠三
    if (n2o >= 2)             { return S_O2O2; }    // 双活二
    if (n2c >= 1)             { return S_CO2 ; }    // 连活二
    if (n2j >= 1)             { return S_JO2 ; }    // 跳一格的活二
    if (n2o >= 1)             { return S_JJO2; }    // 跳两格的活二

    return 0;
}

// 四个方向等级到组合分的表
struct ComboTable
{
    i64 v[10000] = {};

    constexpr ComboTable()
    {
        for (i16 a = 0; a < 10; ++a)
        for (i16 b = 0; b < 10; ++b)
        for (i16 c = 0; c < 10; ++c)
        for (i16 d = 0; d < 10; ++d)
        {
            Level L[4] = { cast_<Level>(a), cast_<Level>(b),
                           cast_<Level>(c), cast_<Level>(d) };
            v[a + b * 10 + c * 100 + d * 1000] = combo_score_calc(L);
        }
    }
};
inline constexpr ComboTable g_combo;

// 四个方向组合分
inline constexpr i64 combo_score(const Level (&L)[4])
{
    return g_combo.v[L[0] + L[1] * 10 + L[2] * 100 + L[3] * 1000];
}

}   // namespace _ai_


/* 终究是错付了

// 6 格窗口判型 (编译期版)
constexpr Level enlevel_calc(const ui8* w)
{
    for (i16 i = 1; i <= 4; ++i) { if (w[i] == 2) { return LV_NONE; } } // 中间四格有敌
    i16 cnt = 0;
    for (i16 i = 0; i < 6; ++i) { if (w[i] == 1) { ++cnt; } }

    if (cnt < 2) { return LV_NONE; }
    if (cnt > 5) { return LV_5; }
    if (cnt == 5 && (w[0] == 1) ^ (w[5] == 1)) { return LV_5; }
    if (cnt == 5) { return LV_S4; }

    if (w[0] || w[5])
    {
        if (w[0] == w[5]) { return LV_NONE; }
        else if (cnt == 4) { return LV_S4; }
        else if (cnt == 3) { return LV_S3; }
    }
    else
    {
        if (cnt == 4) { return LV_O4; }
        else if (cnt == 3) { return (w[1] == 1) && (w[4] == 1) ? LV_JO3 : LV_CO3; }
        else if (cnt == 2)
        {
                 if (w[1] == 1 && w[4] == 1) { return LV_JJO2; }
            else if (w[1] == 1 && w[2] == 1) { return LV_CO2; }
            else if (w[3] == 1 && w[4] == 1) { return LV_CO2; }
            else { return LV_JO2; }
        }
    }
    return LV_NONE;
}

//  9 格窗口到线型的表
struct EnlevelTable
{
    Level v[1 << 16] = {};

    EnlevelTable()
    {
        for (ui32 idx = 0; idx < (1 << 16); ++idx)
        {
            ui8 w[9] = {};
            bool ok = true;

            for (i16 i = 0; i < 4 && ok; ++i)
            {
                w[i] = (idx >> (i << 1)) & 3;
                if (w[i] == 3) { ok = false;}
            }
            for (i16 i = 4; i < 8 && ok; ++i)
            {
                w[i + 1] = (idx >> (i << 1)) & 3;
                if (w[i + 1] == 3) { ok = false;}
            }
            if (!ok) { continue; }
            w[4] = 1;

            Level best = LV_NONE;
            for (i16 i = 0; i < 4; ++i)
            {
                best = std::max(best, enlevel_calc(w + i));
            }

            v[idx] = best;
        }
    }
};
inline EnlevelTable g_enlevel;  // 天哪, 编译步数太多, 只能运行时初始化了 (虽然不掉速)

// 移位算下标 (刚好 16 位)
constexpr ui16 enlevel_index(const ui8* w)
{
    return w[0] | (w[1] << 2) | (w[2] << 4) | (w[3] << 6) |
        (w[5] << 8) | (w[6] << 10) | (w[7] << 12) | (w[8] << 14);
}

//  9 格窗口判型, 返回中心点的 (中心为 1)
inline Level enlevel(const ui8* window)
{
    return g_enlevel.v[enlevel_index(window)];
}
*/
