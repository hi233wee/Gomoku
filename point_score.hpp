#pragma once

#include "DEF.hpp"
#include "GLOBAL.hpp"

#include <algorithm>


inline Level enlevel(ui8* window, i16 bad, i16 cnt) // 判断窗口棋型
{
    if (bad || cnt < 2) { return LV_NONE; }
    if (cnt == 5 && (window[0] == 1) ^ (window[5] == 1)) { return LV_5; }   // 长连的有窗口是 5
    if (cnt == 5) { return LV_S4; }

    if (window[0] || window[5])
    {
        if (window[0] == window[5]) { return LV_NONE; }
        // 两头堵是死
        // 两头都是自己的
        // 不是空得太多
        // 就是是四, 在其他窗口有判断
        else if (cnt == 4) { return LV_S4; }
        else if (cnt == 3) { return LV_S3; }
        // 一端有自己的也算
    }
    else
    {
        if (cnt == 4) { return LV_O4; }
        else if (cnt == 3) {
            return (window[1] == 1) && (window[4] == 1) ? LV_JO3 : LV_CO3;
        }
        else if (cnt == 2)
        {
                 if (window[1] == 1 && window[4] == 1) { return LV_JJO2; }
            else if (window[1] == 1 && window[2] == 1) { return LV_CO2; }
            else if (window[3] == 1 && window[4] == 1) { return LV_CO2; }
            else { return LV_JO2; }
        }
    }
    return LV_NONE;
}


// 判断这条线属于什么型
inline Level line_level(i16 x, i16 y, i16 dx, i16 dy, ui8 me)
{
    ui8 windows[9] = { 0 }; // 总共九个格
    ui8 bad = 0, cnt = 0;

    for (i16 p = -4; p <= 4; ++p)
    {
        ui8 c = cell_at(x + dx * p, y + dy * p, me);
        windows[p + 4] = c;

        if (p <= 1)
        {
            if (c == 2 && p > -4 && p < 1) { ++bad; }
            if (c == 1) { ++cnt; }
        }
    }

    Level best = LV_NONE;

    for (i16 i = 0; i < 4; ++i) // 线性扫描窗口
    {
        best = std::max(best, enlevel(windows + i, bad, cnt));
        if (best == LV_5) { return LV_5; }

		if (i == 3) { break; }
        if (windows[i    ] == 1) { --cnt; }
        if (windows[i + 1] == 2) { --bad; }
        if (windows[i + 5] == 2) { ++bad; }
        if (windows[i + 6] == 1) { ++cnt; }
    }
    return best;
}


inline i64 combo_score(const Level (&L)[4]) // 四个方向组合分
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
    if (n4s >= 1)             { return S_S4  ; }    // 冲(眠)四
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


// 点打分
inline i64 eval_point(i16 x, i16 y, ui8 me)
{
    if (cell_at(x, y, me) == 2) return 0;
	bool has_stone = (bit_at(x, y) != 2);

    if (!has_stone) { bit_put(x, y, me); }

    Level L[4] = {};

    for (i16 d = 0; d < 4; ++d)
    {
        L[d] = line_level(x, y, g_dirs[d][0], g_dirs[d][1], me);
        if (has_stone) { point_levels[d][x + y * SIZE] = L[d]; }
    }

    if (!has_stone) { bit_del(x, y); }

    return combo_score(L);
}
