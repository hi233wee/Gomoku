#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/ai_def.hpp"
#include "engine/ai_global.hpp"
#include "engine/eval.hpp"
#include "engine/threat_bmp.hpp"
#include "engine/gen_moves.hpp"
#include "engine/hash.hpp"


namespace _ai_
{

// 撤销用的旧值快照
struct UndoRec
{
    i64 v = 0;
    i16 x = 0;
    i16 y = 0;
    ui8 d = 0;
    ui8 kind = 0;   // 0 黑 , 1 白 , 2/3 空
    Level lv = LV_NONE;
};

constexpr ui8  UNDO_DEPTH = MAX_DEPTH * 2 + 7;  // 含 QS
constexpr ui16 UNDO_MAX   = UNDO_DEPTH * 64;    // 4 向 8 点 2 色

inline UndoRec undo_stack[UNDO_MAX];
inline ui16    undo_top = 0;
inline ui16    undo_base[UNDO_DEPTH];           // 每层 do_move 前的栈顶
inline ui8     undo_depth = 0;


// 线点值更新
inline void update_line(i16 x, i16 y, ui8 d)
{
    i16 dx = g_dirs[d][0], dy = g_dirs[d][1];
    i16 lo = -4, hi = 4;
    line_span(lo, hi, x, y, dx, dy);

    for (i16 p = lo; p <= hi; ++p)    // 只更新受影响的
    {
        if (p == 0) { continue; }

        i16 nx = x + dx * p, ny = y + dy * p;
        ui16 place = ny * SIZE + nx;

        switch (bit_at(nx, ny))
        {
        case 0:
        {
            Level nl = line_level(nx, ny, d, 0);
            if (nl != point_levels[place][d])
            {
                undo_stack[undo_top++] = { point_val[place], nx, ny, d, 0, point_levels[place][d] };

                point_levels[place][d] = nl;
                board_val[0] -= point_val[place];
                board_val[0] += point_val[place] = combo_score(point_levels[place]);
            }
            break;
        }
        case 1:
        {
            Level nl = line_level(nx, ny, d, 1);
            if (nl != point_levels[place][d])
            {
                undo_stack[undo_top++] = { point_val[place], nx, ny, d, 1, point_levels[place][d] };

                point_levels[place][d] = nl;
                board_val[1] -= point_val[place];
                board_val[1] += point_val[place] = combo_score(point_levels[place]);
            }
            break;
        }
        case 2:
        {
            Level nl0 = line_level(nx, ny, d, 0);
            Level nl1 = line_level(nx, ny, d, 1);
            if (nl0 != empty_levels[0][place][d])
            {
                undo_stack[undo_top++] = { empty_val[0][place], nx, ny, d, 2, empty_levels[0][place][d] };

                empty_levels[0][place][d] = nl0;
                i64 ov = empty_val[0][place], nv = combo_score(empty_levels[0][place]);
                ui8 ok = tbmp_mask(ov), nk = tbmp_mask(empty_val[0][place] = nv);
                sum_empty[0] += nv - ov;
                if (ok != nk) { tbmp_fix(nx, ny, 0, ok, nk); }
            }
            if (nl1 != empty_levels[1][place][d])
            {
                undo_stack[undo_top++] = { empty_val[1][place], nx, ny, d, 3, empty_levels[1][place][d] };

                empty_levels[1][place][d] = nl1;
                i64 ov = empty_val[1][place], nv = combo_score(empty_levels[1][place]);
                ui8 ok = tbmp_mask(ov), nk = tbmp_mask(empty_val[1][place] = nv);
                sum_empty[1] += nv - ov;
                if (ok != nk) { tbmp_fix(nx, ny, 1, ok, nk); }
            }
            break;
        }
        }
    }
}


// 更新点及其影响
inline void update_point(i16 x, i16 y)
{
    for (ui8 d = 0; d < 4; ++d) { update_line(x, y, d); }
    // 受影响的只有其中的对应方向
}


// 试下
inline void do_move(i16 x, i16 y, ui8 me)
{
    undo_base[undo_depth++] = undo_top;

    ++g_step_count;
    bit_put(x, y, me);
    line_put(x, y, me);
    tbmp_del(x, y);
    //move_del(x, y);
    g_key ^= g_z.v[me][y * SIZE + x];

    update_point(x, y);

    ui16 place0 = y * SIZE + x;
    sum_empty[0] -= empty_val[0][place0];
    sum_empty[1] -= empty_val[1][place0];
    for (ui8 d = 0; d < 4; ++d) { point_levels[place0][d] = line_level(x, y, d, me); }
    board_val[me] += point_val[place0] = combo_score(point_levels[place0]);
}


// 撤销
inline void undo_move(i16 x, i16 y, ui8 me)
{
    ui16 place0 = y * SIZE + x;

    board_val[me] -= point_val[place0];
    point_val[place0] = 0;
    for (ui8 d = 0; d < 4; ++d) { point_levels[place0][d] = LV_NONE; }

    --g_step_count;
    bit_del(x, y);
    line_del(x, y);
    sum_empty[0] += empty_val[0][place0];
    sum_empty[1] += empty_val[1][place0];
    tbmp_fix(x, y, 0, 0, tbmp_mask(empty_val[0][place0]));
    tbmp_fix(x, y, 1, 0, tbmp_mask(empty_val[1][place0]));
    //move_fix(x, y, empty_val[0][place0] || empty_val[1][place0]);
    g_key ^= g_z.v[me][y * SIZE + x];

    ui16 base = undo_base[--undo_depth];

    while (undo_top > base)
    {
        --undo_top;
        const UndoRec &r = undo_stack[undo_top];
        ui16 place = r.y * SIZE + r.x;

        switch (r.kind)
        {
        case 0:
        {
            point_levels[place][r.d] = r.lv;
            board_val[0] += r.v - point_val[place];
            point_val[place] = r.v;
            break;
        }
        case 1:
        {
            point_levels[place][r.d] = r.lv;
            board_val[1] += r.v - point_val[place];
            point_val[place] = r.v;
            break;
        }
        case 2:
        {
            empty_levels[0][place][r.d] = r.lv;
            ui8 ok = tbmp_mask(empty_val[0][place]),
                nk = tbmp_mask(r.v);
            sum_empty[0] += r.v - empty_val[0][place];
            empty_val[0][place] = r.v;
            if (ok != nk) { tbmp_fix(r.x, r.y, 0, ok, nk); }
            //move_fix(r.x, r.y, r.v || empty_val[1][place]);
            break;
        }
        case 3:
        {
            empty_levels[1][place][r.d] = r.lv;
            ui8 ok = tbmp_mask(empty_val[1][place]),
                nk = tbmp_mask(r.v);
            sum_empty[1] += r.v - empty_val[1][place];
            empty_val[1][place] = r.v;
            if (ok != nk) { tbmp_fix(r.x, r.y, 1, ok, nk); }
            //move_fix(r.x, r.y, r.v || empty_val[0][place]);
            break;
        }
        }
    }
}

}   // namespace _ai_
