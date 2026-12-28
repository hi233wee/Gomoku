#define _CRT_SECURE_NO_WARNINGS
// 性能诊断 CLI: 每行 "n x1 y1 ...", 输出 "x y depth score ms nodes gen qs"
#include "core/TYPE.hpp"
#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "engine/AI_OPEN.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

namespace
{

ui8 me = 0;

void hard_reset()
{
    std::memset(board, 0, sizeof(board));
    me = 0;
    g_step_count = 0;
    g_turn_side = 0;
    g_last_x = g_last_y = -1;
    _ai_::undo_top = 0;
    _ai_::undo_depth = 0;
    _app_::ai_reset_stats();
}

// 棋盘摆好后全量重建所有缓存 (同 api.cpp 的构建流程, 补上威胁位图)
void rebuild_all()
{
    _ai_::eval_board();
    _ai_::hash_board();
    _ai_::tbmp_rebuild();
}

bool play(i16 x, i16 y)
{
    if (x < 0 || x >= SIZE || y < 0 || y >= SIZE || bit_at(x, y) != 2) { return false; }
    bit_put(x, y, me);
    ++g_step_count;
    g_last_x = x;
    g_last_y = y;
    me ^= 1;
    g_turn_side = me;
    return true;
}

}   // namespace

i32 main(i32 argc, i8 **argv)
{
    ui8 max_depth = argc > 1 ? std::atoi(argv[1]) : _ai_::MAX_DEPTH;
    ui32 budget = argc > 2 ? std::atoi(argv[2]) : 700;
    _ai_::g_perf_max_depth = max_depth;
    g_think_ms = budget;

    std::string line;
    line.reserve(4096);
    while (std::getline(std::cin, line))
    {
        if (line.empty()) continue;
        if (line[0] == 'Q') break;
        i32 n = 0, pos = 0;
        if (std::sscanf(line.c_str(), "%d%n", &n, &pos) != 1) continue;
        hard_reset();
        _ai_::dbg_nodes = 0;
        _ai_::dbg_gen_nodes = 0;
        _ai_::dbg_qs_nodes = 0;
        ci8 *p = line.c_str() + pos;
        bool ok = true;
        for (i32 i = 0; i < n; ++i)
        {
            i32 x = 0, y = 0, used = 0;
            if (std::sscanf(p, "%d %d%n", &x, &y, &used) != 2) { ok = false; break; }
            p += used;
            if (!play(x, y)) { ok = false; break; }
        }
        if (!ok) { std::printf("-1 -1 0 0 0 0 0 0\n"); std::fflush(stdout); continue; }
        rebuild_all();
        Move mv = _app_::ai_think(g_turn_side);
        std::printf("%d %d %d %lld %u %llu %llu %llu\n", mv.x, mv.y,
            g_last_depth, g_last_score, g_last_ms,
            _ai_::dbg_nodes, _ai_::dbg_gen_nodes, _ai_::dbg_qs_nodes);
        std::fflush(stdout);
    }
    return 0;
}
