#pragma once

#include "core/DEF.hpp"
#include "core/GLOBAL.hpp"
#include "core/TYPE.hpp"
#include "engine/root.hpp"
#include "engine/tt.hpp"


namespace _app_
{

inline Move ai_think(ui8 side)
{
    return _ai_::root(side);
}

inline void ai_reset_stats()
{
    g_last_depth = 0;
    g_last_score = 0;
    g_last_ms = 0;
    _ai_::g_tt_gen = 0;
    _ai_::tt_clear();
}

}   // namespace _app_
