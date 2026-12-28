#include <cstring>
#include <atomic>
#include <thread>

#include "core/TYPE.hpp"
#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/AI_OPEN.hpp"
// 取消下一行注释开启字体内嵌版 (先跑 tools/asset/make_font_header.cpp 生成 src/ui/font_data.hpp)
#include "ui/FONT_EMBED.hpp"
#include "ui/UI_OPEN.hpp"


namespace _app_
{

inline i16 step_x[SIZE * SIZE + 7] = { -1 };
inline i16 step_y[SIZE * SIZE + 7] = { -1 };    // 第一位置 -1
inline ui8 me = 0;  // 0 黑 , 1 白 , 2 空

inline std::thread ai_thread;
inline std::atomic<bool> ai_done{ false };
inline Move ai_move{ -1, -1 };


// 落一手
static void play(i16 x, i16 y)
{
    bit_put(x, y, me);
    ++g_step_count;
    step_x[g_step_count] = x;
    step_y[g_step_count] = y;
    g_last_x = x;
    g_last_y = y;

    if (check_win(x, y, me)) { g_winner = me + 1; }
    if (g_step_count >= SIZE * SIZE) { g_winner = 3; }
    me ^= 1;
    g_turn_side = me;

    ui_sync_real();
}


static void reset()
{
    memset(board, 0, sizeof(board));
    memset(step_x, 0, sizeof(step_x));
    memset(step_y, 0, sizeof(step_y));
    step_x[0] = step_y[0] = -1;

    me = g_winner = 0;
    g_step_count = 0;
    g_turn_side = 0;
    g_last_x = g_last_y = -1;

    ai_reset_stats();
    ui_sync_real();
}


static void undo()
{
    g_last_depth = 0;
    g_last_score = 0;
    g_last_ms = 0;

    if (g_step_count == 0) { return; }

    bit_del(step_x[g_step_count], step_y[g_step_count]);
    me ^= 1;
    g_winner = 0;
    g_turn_side = me;

    --g_step_count;
    g_last_x = step_x[g_step_count];
    g_last_y = step_y[g_step_count];

    ui_sync_real();
}


// 取消后台搜索, 置 abort, 等待线程收尾
static void cancel_ai()
{
    if (!g_ai_busy) { return; }

    g_abort.store(true, std::memory_order_relaxed);
    if (ai_thread.joinable()) { ai_thread.join(); }
    g_abort.store(false, std::memory_order_relaxed);

    g_ai_busy = false;
    ai_done = false;
}


static i32 run()
{
    ui_init();
    ai_reset_stats();
    ui_sync_real();

    while (window_open())
    {
        // 后台搜索完成, 回收线程并落子
        if (g_ai_busy && ai_done.load(std::memory_order_acquire))
        {
            if (ai_thread.joinable()) { ai_thread.join(); }
            g_ai_busy = false;
            ai_done = false;

            if (ai_move.x >= 0) { play(ai_move.x, ai_move.y); }
        }

        for (;;)
        {
            Event ev = poll();

            if (ev.type == EventType::None) { break; }
            if (ev.type == EventType::Close) { cancel_ai(); close(); return 0; }

            if (ev.type == EventType::Place && !g_winner)
            {
                if (ev.x >= 0 && ev.x < SIZE && ev.y >= 0 && ev.y < SIZE
                    && bit_at(ev.x, ev.y) == 2)
                {
                    play(ev.x, ev.y);
                }
            }

            if (ev.type == EventType::Reset) { cancel_ai(); reset(); }

            if (ev.type == EventType::Undo) { cancel_ai(); undo(); }

            if (ev.type == EventType::AI && !g_winner && !g_ai_busy)
            {
                g_ai_busy = true;
                ai_done = false;
                // 线程进入 root 之前也算搜索中, 防止 UI 抄盘插进启动窗口读到半改的 board
                g_search_active.store(true, std::memory_order_release);

                ui8 const side = me;
                ai_thread = std::thread([side]() {
                    ai_move = ai_think(side);
                    ai_done.store(true, std::memory_order_release);
                });
            }
        }

        if (!need_draw())
        {
            idle_wait();
            continue;
        }

        draw();

        Event h = hover();
        if (!g_ai_busy && !g_winner && h.type == EventType::Hover && bit_at(h.x, h.y) == 2)
        {
            draw_hover(h.x, h.y, me);
        }

        if (g_winner) { draw_result(); }

        present();
    }

    cancel_ai();
    return 0;
}

}   // namespace _app_


i32 main()  // main() 必须放全局命名空间里
{
    return _app_::run();
}
