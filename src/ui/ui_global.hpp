#pragma once

#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/layout.hpp"
#include "ui/ui_type.hpp"

#include <SFML/Graphics.hpp>
#include <thread>


#ifdef _WIN32
// 只声明用到的 Win32 函数, 避免 include windows.h 撞名
struct WinPoint { i32 x; i32 y; };
extern "C" __declspec(dllimport) i32 __stdcall GetCursorPos(WinPoint *pt);
extern "C" __declspec(dllimport) void *__stdcall WindowFromPoint(WinPoint pt);
extern "C" __declspec(dllimport) void *__stdcall GetAncestor(void *hwnd, ui32 flags);
#endif


// UI 运行期状态, 窗口 / 字体 / 版面 / 交互
namespace _ui_
{
    inline Window g_window;             // 唯一的窗口
    inline Font   g_font;               // 唯一的字体
    inline bool   g_drag = false;       // 滑条是否正在拖
    inline bool   g_dirty = true;       // 需要重绘 (事件 / 落子 / 缩放后置位)
    inline bool   g_mouse_over = false; // 上一帧画出时鼠标是否在可操作区且本窗口在最上层

    inline ui64   g_real_board[SIZE] = { 0 };   // 真实棋盘快照
    inline ui64   g_snap_board[SIZE] = { 0 };   // 搜索棋盘快照
    inline ui16   g_fs_steps = 0;               // 步数快照
    inline ui8    g_fs_depth = 0;               // 深度快照
    inline i64    g_fs_score = 0;               // 局面分快照
    inline ui32   g_fs_ms = 0;                  // 用时快照

    // 帧首快照握手: 只有 UI 调 (搜索线程在 tick() 检查点配合)
    // 返回后到 ui_copy_end() 之间 board / 统计量不会被搜索改写, 必须配对
    inline void ui_copy_begin()
    {
        ui32 r = g_ui_req.load(std::memory_order_relaxed) + 1;
        g_ui_req.store(r, std::memory_order_release);

        while (g_search_active.load(std::memory_order_acquire)
            && g_ui_ack.load(std::memory_order_acquire) != r) { std::this_thread::yield(); }
    }
    inline void ui_copy_end()
    {
        g_ui_done.store(g_ui_req.load(std::memory_order_relaxed), std::memory_order_release);
    }

    // 缩放, 建窗口用逻辑像素 (需要自己计算) , 显示出来用物理像素 (系统自动缩放)
    inline Vec2f g_dpi = { 1.f, 1.f };

    // 当前版面
    inline Layout g_lay = make_layout(WINDOW_W, WINDOW_H);


    // 从某棋盘读子
    inline ui8 ui_bit_at(cui64 *b, i16 x, i16 y)
    {
        ui8 v = (b[y] >> (x << 1)) & 0b11;
        if (v & 0b01) { return 0; }
        if (v & 0b10) { return 1; }
        return 2;
    }
    // 从真实棋盘读子
    inline ui8 real_at(i16 x, i16 y) { return ui_bit_at(g_real_board, x, y); }
    // 从搜索棋盘读子
    inline ui8 snap_at(i16 x, i16 y) { return ui_bit_at(g_snap_board, x, y); }


    // dpi 的 xy
    inline Vec2f pixel_ratio_xy()
    {
        return Vec2f(g_dpi.x > 0.f ? g_dpi.x : 1.f, g_dpi.y > 0.f ? g_dpi.y : 1.f);
    }


    // 鼠标是否在可操作区域 (棋盘 / 面板) 内, 且鼠标处最上层窗口是本窗口
    inline bool cursor_over_ui()
    {
        Layout const &L = g_lay;
        Vec2f const p = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));

        bool const in_board = p.x >= L.board_x && p.x <= L.board_x + L.board_side
            && p.y >= L.board_y && p.y <= L.board_y + L.board_side;
        bool const in_panel = p.x >= L.panel_x && p.x <= L.panel_x + L.panel_w
            && p.y >= L.panel_y && p.y <= L.panel_y + L.panel_h;
        if (!in_board && !in_panel) { return false; }

#ifdef _WIN32
        WinPoint pt{};
        if (!GetCursorPos(&pt)) { return false; }
        void *const hit = WindowFromPoint(pt);
        void *const root = hit ? GetAncestor(hit, 2u) : nullptr;    // GA_ROOT = 2
        void *const self = g_window.getNativeHandle();
        if (root != self) { return false; }
#endif
        return true;
    }


    // 窗口尺寸变化, 传进来物理像素, 换算成逻辑像素
    inline void resize(Vec2u size)
    {
        Vec2f d = pixel_ratio_xy();
        cf32 w = size.x > 0 ? size.x / d.x : 1.f;
        cf32 h = size.y > 0 ? size.y / d.y : 1.f;

        g_window.setView(sf::View(RectF({ 0.f, 0.f }, { w, h })));
        g_lay = make_layout(w, h);
        g_dirty = true;
    }
}
