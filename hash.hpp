#pragma once

#include <random>
#include <cstring>

#include "point_score.hpp"

typedef unsigned long long ui64;


inline ui64* g_z[2] = { nullptr };	// 哈希表
inline ui64 g_key = 0;	// 局面哈希值


template <cui16 SIZE>	// 哈希表初始化
inline void init_zobrist()
{
	g_z[0] = new ui64[SIZE * SIZE]();
	g_z[1] = new ui64[SIZE * SIZE]();
	std::mt19937_64 rng(7777777); // 没有问题, 放心使用

	for (i16 y = 0; y < SIZE; ++y)
		for (i16 x = 0; x < SIZE; ++x)
			for (ui8 c = 0; c < 2; ++c)
				g_z[c][y * SIZE + x] = rng();
}

/*
template <cui16 SIZE>	// 哈希异或
inline void hash_toggle(ui64& h, i16 x, i16 y, ui8 me)
{
	h ^= g_z[me - 1][y * SIZE + x]; // 黑 0, 白 1
}*/


template <cui16 SIZE>	// 局面哈希
inline void hash_board(ui8 (&board)[SIZE][SIZE])
{
    g_key = 0;
    for (i16 y = 0; y < SIZE; ++y)
        for (i16 x = 0; x < SIZE; ++x)
			if (board[y][x]) { g_key ^= g_z[board[y][x] - 1][y * SIZE + x]; }
}
