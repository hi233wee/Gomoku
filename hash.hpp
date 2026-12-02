#pragma once

#include "GLOBAL.hpp"

#include <random>
#include <cstring>

#include "point_score.hpp"


// 哈希表初始化
inline void init_zobrist()
{
	std::mt19937_64 rng(7777777); // 没有问题, 放心使用

	for (i16 y = 0; y < SIZE; ++y)
		for (i16 x = 0; x < SIZE; ++x)
			for (ui8 c = 0; c < 2; ++c)
				g_z[c][y * SIZE + x] = rng();
}

/*
// 哈希异或
inline void hash_toggle(ui64& h, i16 x, i16 y, ui8 me)
{
	h ^= g_z[me][y * SIZE + x]; // 黑 0, 白 1
}*/


// 局面哈希
inline void hash_board()
{
    g_key = 0;
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
			{
				ui8 c = bit_at(x, y);
				if (c != 2) { g_key ^= g_z[c][y * SIZE + x]; }
			}
}
