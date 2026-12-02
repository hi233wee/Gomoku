#pragma once

#include "DEF.hpp"

#include <chrono>


inline ui64 board[2][SIZE] = { 0 };         // 0 黑 , 1 白 , 2 空


inline constexpr i16 g_dirs[4][2] = { { 1,0 },{ 0,1 },{ 1,1 },{ 1,-1 } };   // 四个方向


inline ui8 bit_at(i16 x, i16 y)             // 0 黑 , 1 白 , 2 空
{
    if ((board[0][y] >> x) & 1ull) { return 0; }
    if ((board[1][y] >> x) & 1ull) { return 1; }
    return 2;
}
inline void bit_put(i16 x, i16 y, ui8 me) { board[me][y] |= (1ull << x); }
inline void bit_del(i16 x, i16 y) { board[0][y] &= ~(1ull << x); board[1][y] &= ~(1ull << x); }


inline ui8 cell_at(i16 x, i16 y, ui8 me)    // 0 空 , 1 我方 , 2 敌方或越界
{
    if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) { return 2; }
    ui8 c = bit_at(x, y);
    return c == 2 ? 0 : (c == me ? 1 : 2);
}


// 局面 / 评估
inline Level point_levels[4][SIZE * SIZE];  // 每点每方向的型
inline i64 point_val[SIZE * SIZE];          // 每点的组合分
inline i64 board_val[3] = { 0 };            // 双方局面分


// 哈希
inline ui64 g_z[2][SIZE * SIZE];            // 哈希表
inline ui64 g_key = 0;                      // 局面哈希值


// 置换表
inline TTEntry g_tt[TT_SIZE];


// 搜索
inline i16 g_ttx = -1;                      // 置换表手
inline i16 g_tty = -1;


// 计时
using Clock = std::chrono::steady_clock;
inline bool g_overtime = false;
inline Clock::time_point g_time_limit = Clock::now();
inline ui16 g_nodes = 0;                    // 访问次数


struct Mask5Table    // 五格模版: 左右各 2 格, 贴边直接截断
{
    ui64 v[SIZE] = {};

    constexpr Mask5Table()
    {
        for (i16 x = 0; x < SIZE; ++x)
            for (i16 i = (x > 1 ? x - 2 : 0); i <= (x < SIZE - 2 ? x + 2 : SIZE - 1); ++i)
                v[x] |= (1ull << i);
    }
};
inline constexpr Mask5Table g_mask5;
