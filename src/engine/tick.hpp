#pragma once

#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"

#include <chrono>
#include <atomic>
#include <thread>


// 搜索计时
namespace _ai_
{

#ifdef GOMOKU_WEB_HOOK
extern "C" void gomoku_web_hook();
#endif

using steady_clock = std::chrono::steady_clock;
using milliseconds = std::chrono::milliseconds;

inline bool overtime = false;
inline steady_clock::time_point time_limit = steady_clock::now();
inline steady_clock::time_point time_begin = steady_clock::now();
inline ui16 check_nodes = 0;    // 访问次数

// 搜索期间置位 (root 入口 RAII), 供 ui_copy_begin 判断有没有 worker 在跑
struct SearchScope
{
    SearchScope() { g_search_active.store(true, std::memory_order_release); }
    ~SearchScope() { g_search_active.store(false, std::memory_order_release); }
};


// 只检查有没有发现超时
inline bool intime()
{
    return !overtime;
}


// 初始化预算
inline void timer_start(cui32 ms)
{
    overtime = false;
    time_begin = steady_clock::now();
    time_limit = time_begin + milliseconds(ms);
}


// 已花费的时间
inline ui32 elapsed_time()
{
    return cast_<ui32>(std::chrono::duration_cast<milliseconds>(
        steady_clock::now() - time_begin).count());
}


// 统一检查点, 计访问次数, 返回是否退出
inline bool tick()
{
    ui32 n = ++check_nodes;

    if ((n & TIME_CHECK) == 0)
    {
        if (g_abort.load(std::memory_order_relaxed)) { overtime = true; }
        else if (steady_clock::now() > time_limit) { overtime = true; }
        if (overtime) { return true; }
    }

#ifdef GOMOKU_WEB_HOOK
    // 网页 worker 定期把搜索临时盘与实时统计推给主线程 (每 65536 节点一次)
    if ((n & 65535) == 0) { gomoku_web_hook(); }
#endif

    if ((n & UI_CHECK) == 0)
    {
        g_last_ms = elapsed_time();

        ui32 r = g_ui_req.load(std::memory_order_acquire);
        if (r != g_ui_done.load(std::memory_order_relaxed))
        {
            g_ui_ack.store(r, std::memory_order_release);
            while (g_ui_done.load(std::memory_order_acquire) != r) { std::this_thread::yield(); }
        }
    }

    return overtime;
}

}
