#pragma once

#include "GLOBAL.hpp"

#include <chrono>


inline bool intime()	// 根用
{
    return !g_overtime; // 防止出来之后才超时被跳过
}


inline bool over_time()	// 枝用
{
	// 每个节点都查就太费时
    if (++g_nodes & 1023) { return g_overtime; }
	g_nodes = 0;
	if (Clock::now() > g_time_limit) { g_overtime = true; }
	return g_overtime;
}


template<ui16 AI_TIME>	// 初始化
inline void timer_start()
{
	g_overtime = false;
	g_time_limit = Clock::now() + std::chrono::milliseconds(AI_TIME);
}
