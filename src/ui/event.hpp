#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "ui/ui_def.hpp"
#include "ui/ui_global.hpp"
#include "ui/ui_type.hpp"
#include "ui/ui.hpp"

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <optional>


namespace _ui_
{
inline std::optional<sf::Event> g_pending_event;    // 等待到的事件, 下次 poll 优先取


// 取一个事件, 先取等待时暂存的, 再 poll
inline std::optional<sf::Event> next_event()
{
    if (g_pending_event)
    {
        std::optional<sf::Event> ev = g_pending_event;
        g_pending_event.reset();
        return ev;
    }
    return g_window.pollEvent();
}


// 空闲时阻塞等事件, 最多等 ms 毫秒, 可能提前返回, 返回是否等到
inline bool wait_ui_event(ui32 ms)
{
    if (!g_pending_event) { g_pending_event = g_window.waitEvent(sf::milliseconds(ms)); }
    return g_pending_event.has_value();
}


// 由横坐标反算思考时间
inline void set_think_from_x(cf32 x)
{
    Layout const &L = g_lay;

    // 圆钮边缘顶到轨道边缘就到头了
    cf32 x0 = L.slider_x0;
    cf32 x1 = L.slider_x1;
    f32 t = (std::clamp(x, x0, x1) - x0) / (x1 - x0);
    t = std::clamp(t, 0.f, 1.f);

    // 140 个刻度等分轨道
    ui16 tick = cast_<ui16>(t * THINK_TICK_MAX + 0.5f);
    tick = std::min(tick, THINK_TICK_MAX);
    g_think_ms = think_from_tick(tick);
}


// 访问交互事件
inline Event poll_ui()
{
    while (auto event = next_event())
    {
        if (event->is<sf::Event::Closed>())
        {
            return { EventType::Close };
        }

        // 拖边缩放
        if (auto *resized = event->getIf<sf::Event::Resized>())
        {
            resize(resized->size);
            continue;
        }

        if (auto *moved = event->getIf<sf::Event::MouseMoved>())
        {
            if (g_drag && !g_ai_busy)
            {
                set_think_from_x(g_window.mapPixelToCoords(moved->position).x);
                g_dirty = true;
                continue;
            }

            // 只有鼠标在可操作区且本窗口在最上层才重绘
            // 刚离开时补一帧清掉旧悬停, 之后在外面的移动不再画
            if (cursor_over_ui() || g_mouse_over) { g_dirty = true; }
            continue;
        }

        if (event->is<sf::Event::MouseEntered>())
        {
            if (cursor_over_ui() || g_mouse_over) { g_dirty = true; }
            continue;
        }

        if (event->is<sf::Event::MouseLeft>())
        {
            if (g_mouse_over || g_drag) { g_dirty = true; }
            continue;
        }

        // 其余事件很少, 一律重绘
        g_dirty = true;

        if (auto *released = event->getIf<sf::Event::MouseButtonReleased>())
        {
            if (released->button == sf::Mouse::Button::Left) { g_drag = false; }
            continue;
        }

        auto *mouse = event->getIf<sf::Event::MouseButtonPressed>();
        if (!mouse || mouse->button != sf::Mouse::Button::Left) { continue; }

        Layout const &L = g_lay;
        Vec2f const p = g_window.mapPixelToCoords(mouse->position);

        bool const in_panel = p.x >= L.panel_x && p.x <= L.panel_x + L.panel_w
            && p.y >= L.panel_y && p.y <= L.panel_y + L.panel_h;

        // 思考期只放行「撤销 / 重开」(会取消搜索), 其余点击忽略
        if (g_ai_busy)
        {
            if (in_panel)
            {
                if (button_rect(BTN_UNDO).contains(p)) { return { EventType::Undo }; }
                if (button_rect(BTN_RESET).contains(p)) { return { EventType::Reset }; }
            }
            continue;
        }

        // 右侧面板 (竖版时在棋盘下方)
        if (in_panel)
        {
            // 滑条, 上下左右各留 hit 范围, 方便点
            if (std::abs(p.y - L.slider_cy) <= L.slider_hit
                && p.x >= L.track_x0 - L.slider_hit
                && p.x <= L.track_x1 + L.slider_hit)
            {
                g_drag = true;
                set_think_from_x(p.x);
                continue;
            }

            if (button_rect(BTN_AI).contains(p)) { return { EventType::AI }; }
            if (button_rect(BTN_UNDO).contains(p)) { return { EventType::Undo }; }
            if (button_rect(BTN_RESET).contains(p)) { return { EventType::Reset }; }
            continue;
        }

        // 棋盘 (极窄窗里棋盘被压成 0, 此时不判落子, 防止 0/0)
        if (L.board_cell <= 0.f) { continue; }

        i16 gx = cast_<i16>(std::round((p.x - L.board_x - L.board_offset) / cast_<f64>(L.board_cell)));
        i16 gy = cast_<i16>(std::round((p.y - L.board_y - L.board_offset) / cast_<f64>(L.board_cell)));
        return { EventType::Place, gx, gy };
    }

    return {};
}


// 访问悬停位置
inline Event poll_hover()
{
    Layout const &L = g_lay;

    if (L.board_cell <= 0.f) { return {}; } // 极窄窗棋盘为 0, 不判悬停
    if (!cursor_over_ui()) { return {}; }    // 鼠标不在可操作区 / 被别的窗口盖住

    Vec2f const world = g_window.mapPixelToCoords(sf::Mouse::getPosition(g_window));
    i16 gx = cast_<i16>(std::round((world.x - L.board_x - L.board_offset) / cast_<f64>(L.board_cell)));
    i16 gy = cast_<i16>(std::round((world.y - L.board_y - L.board_offset) / cast_<f64>(L.board_cell)));

    if (gx < 0 || gx >= SIZE || gy < 0 || gy >= SIZE) { return {}; }
    return { EventType::Hover, gx, gy };
}

}   // namespace _ui_
