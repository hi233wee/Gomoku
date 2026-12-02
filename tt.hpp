#pragma once

#include "TYPE.hpp"

#include <cstring>

#include "GLOBAL.hpp"


inline TTEntry* tt_slot(ui64 h) //  查表 (无命中检查)
{
    return &g_tt[h & (TT_SIZE - 1)];
}


inline TTEntry* tt_probe(ui64 h)    //  查表 (带命中检查)
{
    TTEntry* e = tt_slot(h);
    return (e->flag && e->key == h) ? e : nullptr;
}


inline void tt_store(TTEntry entry) // 存表
{
    TTEntry* e = tt_slot(entry.key);
	if (e->depth > entry.depth) { return; } // 更深更有价值
	if (e->depth == entry.depth && e->flag == TT_EXACT) { return; }

    *e = entry;
}

/*
inline void tt_clear()  // 清表
{
    std::memset(g_tt, 0, sizeof(g_tt));
    return;
}*/
