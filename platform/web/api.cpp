// WASM 版引擎入口: 只依赖搜索/评估, 不碰 SFML
//
// 前端每次调用时把整个棋盘传进来 (225 个 int,0=黑 1=白 2=空),
// 引擎重算一遍缓存再搜索. eval_board 只要 23 µs, 比维护两份状态更省心.
//
// 导出的 C 接口:
//   gomoku_ai(me, think_ms)  搜索一手, 返回搜到的主搜索深度
//   gomoku_last_x/y()        上一手搜索结果
//   gomoku_win(x, y, me)     落子后是否成五 (扫描版, 不依赖缓存)

#include <emscripten/emscripten.h>

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/root.hpp"

// 本文件是 AI 的另一个入口, 内部名字直接摊开
using namespace _ai_;

#ifdef GOMOKU_WEB_HOOK
EM_JS(void, js_gomoku_tick, (), {
    if (typeof globalThis.__gomokuTick === 'function') { globalThis.__gomokuTick(); }
});

extern "C" void gomoku_web_hook()
{
    js_gomoku_tick();
}
#endif

namespace {

i32 g_lx = SIZE / 2;
i32 g_ly = SIZE / 2;
i32 g_depth = 0;
i32 g_score_lo = 0;   // 根分值低 32 位
i32 g_score_hi = 0;   // 根分值高 32 位

void set_score(i64 v)
{
    g_score_lo = cast_<i32>(v & 0xFFFFFFFFLL);
    g_score_hi = cast_<i32>((v >> 32) & 0xFFFFFFFFLL);
}

void clear_all()
{
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x) { bit_del(x, y); }

    g_step_count = 0;
    undo_top = 0;
    undo_depth = 0;
    board_val[0] = board_val[1] = 0;

    for (i16 i = 0; i < SIZE * SIZE; ++i)
    {
        point_val[i] = 0;
        empty_val[0][i] = empty_val[1][i] = 0;
        for (i16 d = 0; d < 4; ++d)
        {
            point_levels[i][d] = LV_NONE;
            empty_levels[0][i][d] = LV_NONE;
            empty_levels[1][i][d] = LV_NONE;
        }
    }
}

}   // namespace


extern "C" {

// 从 225 个格子重建棋盘并重算全部缓存
void gomoku_set_board(ci32 *cells, i32 count)
{
    clear_all();

    ci32 n = (count < SIZE * SIZE) ? count : SIZE * SIZE;
    for (i32 i = 0; i < n; ++i)
    {
        if (cells[i] == 0 || cells[i] == 1)
        {
            bit_put(i % SIZE, i / SIZE, cells[i]);
            ++g_step_count;
        }
    }

    undo_top = 0;
    undo_depth = 0;

    eval_board();
    hash_board();
}

// 搜索一手, 返回主搜索到达的深度 (0 表示无棋可下)
i32 gomoku_ai(i32 me, i32 think_ms)
{
    g_abort.store(false, std::memory_order_relaxed);
    g_think_ms = think_ms < 50 ? 50 : think_ms;

    Move m = _ai_::root(me);
    if (m.x < 0)
    {
        g_lx = g_ly = SIZE / 2;
        g_depth = 0;
        set_score(g_last_score);
        return 0;
    }

    g_lx = m.x;
    g_ly = m.y;
    g_depth = g_last_depth;
    set_score(g_last_score);
    return g_depth;
}

i32 gomoku_last_x() { return g_lx; }
i32 gomoku_last_y() { return g_ly; }
i32 gomoku_last_depth() { return g_depth; }
i32 gomoku_score_lo() { return g_score_lo; }
i32 gomoku_score_hi() { return g_score_hi; }

// 落子后判胜
i32 gomoku_win(i32 x, i32 y, i32 me)
{
    return check_win(x, y, me) ? 1 : 0;
}

// 棋盘上已落子数 (用于判和)
i32 gomoku_stone_count()
{
    i32 n = 0;
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
            if (bit_at(x, y) != 2) { ++n; }
    return n;
}

// 搜索中的实时棋盘 (含搜索临时子, 供前端画虚影)
void gomoku_snapshot(i32 *cells, i32 count)
{
    i32 n = (count < SIZE * SIZE) ? count : SIZE * SIZE;
    for (i32 i = 0; i < n; ++i)
        cells[i] = bit_at(i % SIZE, i / SIZE);
}

i32 gomoku_live_depth()   { return g_last_depth; }
i32 gomoku_live_ms()      { return elapsed_time(); }
i32 gomoku_live_score_lo() { return cast_<i32>(g_last_score & 0xFFFFFFFFLL); }
i32 gomoku_live_score_hi() { return cast_<i32>((g_last_score >> 32) & 0xFFFFFFFFLL); }

void gomoku_abort() { g_abort.store(true, std::memory_order_relaxed); }

}   // extern "C"
