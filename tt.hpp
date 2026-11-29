#pragma once

#include <cstring>

#include "point_score.hpp"

typedef unsigned long long ui64;

constexpr ui64 TT_SIZE = 1 << 18;   // 表大小

enum TTFlag : ui8 { TT_NONE = 0, TT_EXACT, TT_LOWER, TT_UPPER };

struct TTEntry  // 置换表点
{
    ui64 key  = 0;
    i64 score = 0;
    i16 depth = 0;
    i16 mx    = 0;
    i16 my    = 0;
    ui8 flag  = TT_NONE;
};
inline TTEntry g_tt[TT_SIZE];   // 置换表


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
