#pragma once

#include <iostream>

#include "search.hpp"

// 点打分: point_score.hpp
// 
// 给整个局面打分: board_score.hpp
// 
// 候选点生成与排序: gen_moves.hpp
// 
// 搜索: search.hpp
// 
// 哈希: hash.hpp
// 
// 置换表: tt.hpp
// 
// 调参

static constexpr ui8  AI_DEPTH = 77;
static constexpr ui16 AI_LIMIT = 17;
static constexpr ui16 AI_TIME  = 777;


// 初始化
inline void init_AI()
{
	init_zobrist();
}


inline std::mt19937_64& ai_rng()	// 同分随机候选
{
	static std::mt19937_64 e(std::random_device{}());
	return e;
}


// 打乱同分候选
inline void shuffle_ties(Move* list, i16 n)
{
	i16 i = 0;
	while (i < n)
	{
		i16 j = i + 1;
		while (j < n && list[j].score == list[i].score) { ++j; }

		if (j - i > 1) { std::shuffle(list + i, list + j, ai_rng()); }
		i = j;
	}
}


// 最佳手优先
inline void AI_put_first(Move(&list)[SIZE * SIZE], i16 n,  ui8 d)
{
	if (TTEntry* entry = tt_probe(g_key); entry && entry->depth >= d)	// 查表
	{
		g_ttx = entry->mx;
		g_tty = entry->my;
		for (i16 i = 0; i < n; ++i)
		{
			if (list[i].x == g_ttx && list[i].y == g_tty)
			{
				for (; i > 0; --i) { std::swap(list[i], list[i - 1]); }
				return;
			}
		}
		for (i16 i = n; i > 0; --i) { std::swap(list[i], list[i - 1]); }
		list[0].x = entry->mx;
		list[0].y = entry->my;
	}
}


// 主函数
inline sf::Vector2u AI(cui8 me)
{
	timer_start<AI_TIME>();

	Move list[SIZE * SIZE];
	i16 n = gen_moves(me, AI_LIMIT, list);
	if (n <= 0) { return sf::Vector2u(0, 0); }
	shuffle_ties(list, n);

	// if (AI_DEPTH <= 0) { return sf::Vector2u(list[0].x, list[0].y); }

	eval_board(me);
	hash_board();

	for (ui8 d = 2; d <= AI_DEPTH; d += 2) // 迭代加深方便控时
	{
		AI_put_first(list, n, d);

		i16 tmpi = 0;
		i64 tmpv = -INF - d;

		for (i16 i = 0; i < n && intime(); ++i)
		{
			do_move(list[i].x, list[i].y, me);

			if (check_win(list[i].x, list[i].y, me))
			{
				bit_del(list[i].x, list[i].y);
				return sf::Vector2u(list[i].x, list[i].y);
			}
			else
			{
				i64 v = -negamax(me ^ 1,
					-INF, -tmpv, d - 1, 1);
				if (v > tmpv) { tmpv = v; tmpi = i; }
			}

			undo_move(list[i].x, list[i].y, me);
		}
		if (!intime()) { break; } // 不用 over_time()

		std::swap(list[0], list[tmpi]);

		tt_store(TTEntry{ g_key, tmpv, d, list[0].x, list[0].y, TT_EXACT });
	}

	return sf::Vector2u(list[0].x, list[0].y); // 最佳都被换到 0
}
// 待办:
//   2. VCF: 只搜"冲四 -> 必应"这条强制线, 每步都是强制手, 能穿 20~30 步, 补深度不够的洞
//   3. Quiescence: 叶子只搜强制手(冲四/活四)直到安静, 别在"还在打"的局面硬评估
//   7. LMR: 排序靠后的手先按 depth-2 搜, 结果超过 alpha 再补搜, 省 20~30%
