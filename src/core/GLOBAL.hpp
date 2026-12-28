#pragma once

#include "core/DEF.hpp"
#include "core/TYPE.hpp"

#include <algorithm>
#include <atomic>


inline ui64 board[SIZE] = { 0 };        // 位棋盘, 每格 2bit, 0空, 1黑, 2白

inline ui8  g_turn_side  = 0;           // 轮到谁
inline ui8  g_winner = 0;               // 0 没结束, 1 黑, 2 白, 3 平

inline i16  g_last_x = -1;              // 最后一手
inline i16  g_last_y = -1;

inline ui32 g_think_ms = THINK_DEFAULT; // 思考时间

inline ui16 g_step_count = 0;           // 总手数
inline ui8  g_last_depth = 0;
inline i64  g_last_score = 0;
inline ui32 g_last_ms    = 0;

inline bool g_ai_busy = false;                      // AI 思考中
inline std::atomic<bool> g_search_active = false;   // root() 搜索期间为 true
inline std::atomic<bool> g_abort = false;           // 外部取消搜索 (撤销/重置)

inline std::atomic<ui32> g_ui_req = 0;              // UI 请求代
inline std::atomic<ui32> g_ui_ack = 0;              // 搜索线程已停在检查点
inline std::atomic<ui32> g_ui_done = 0;             // UI 已抄完



// 取点状态, 0 黑 , 1 白 , 2 空
inline ui8 bit_at(i16 x, i16 y)
{
    ui8 v = (board[y] >> (x << 1)) & 0b11;
    if (v & 0b01) { return 0; }
    if (v & 0b10) { return 1; }
    return 2;
}
// 放置棋子
inline void bit_put(i16 x, i16 y, ui8 me) { board[y] |= (1ull << (x << 1 | me)); }
// 删除棋子
inline void bit_del(i16 x, i16 y) { board[y] &= ~(3ull << (x << 1)); }



inline constexpr i16 g_dirs[4][2] = { { 1,0 },{ 0,1 },{ 1,1 },{ 1,-1 } };

constexpr void line_span(i16 &lo, i16 &hi, i16 x, i16 y, i16 dx, i16 dy)   // 这条线在棋盘内的 p 范围
{
    if (dx > 0)      { lo = std::max<i16>(lo, -x);             hi = std::min<i16>(hi, SIZE - 1 - x); }
    else if (dx < 0) { lo = std::max<i16>(lo, x - (SIZE - 1)); hi = std::min<i16>(hi, x); }
    if (dy > 0)      { lo = std::max<i16>(lo, -y);             hi = std::min<i16>(hi, SIZE - 1 - y); }
    else if (dy < 0) { lo = std::max<i16>(lo, y - (SIZE - 1)); hi = std::min<i16>(hi, y); }
}


// 落子之后判断 (不依赖 AI 缓存)
inline bool check_win(i16 x, i16 y, ui8 me)
{
    for (i16 d = 0; d < 4; ++d)
    {
        i16 n = 1;

        i16 lo = -4, hi = 4;
        i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
        line_span(lo, hi, x, y, dx, dy);

        for (i16 p = 1; p <= hi; ++p)
        {
            if (bit_at(x + p * dx, y + p * dy) != me) { break; }
            ++n;
        }
        for (i16 p = -1; p >= lo; --p)
        {
            if (bit_at(x + p * dx, y + p * dy) != me) { break; }
            ++n;
        }

        if (n >= 5) { return true; }
    }

    return false;
}
