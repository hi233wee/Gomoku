#pragma once

#include <bit>

#include "point_score.hpp"

constexpr double Mine_W = 1.0;
constexpr double  Opp_W = 0.9; // 暂时先这样


// 候选点生成
inline i16 gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])
{
	ui64 cand[SIZE] = {};	// 候选位图, 每行一份

	for (i16 y = 0; y < SIZE; ++y)	// 扫全盘: 有子的地方把五格模版铺进上下三行
	{
		ui64 occ = board[0][y] | board[1][y];

		while (occ)
		{
			i16 x = static_cast<i16>(std::countr_zero(occ));
			occ &= occ - 1;

			ui64 m = g_mask5.v[x];

			for (i16 yy = (y > 2 ? y - 2 : 0); yy <= (y < SIZE - 3 ? y + 2 : SIZE - 1); ++yy)
			{
				cand[yy] |= m;
			}
		}
	}

	i16 n = 0;

	for (i16 y = 0; y < SIZE; ++y)
	{
		ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);	// 只留空格

		while (bits)
		{
			i16 x = static_cast<i16>(std::countr_zero(bits));
			bits &= bits - 1;

			i64 mine = eval_point(x, y, me);
			i64 opp  = eval_point(x, y, me ^ 1);

			i64 s;
			if (mine >= S_5)     s = S_5 << 7;	// 防止去堵 4
			else                 s = static_cast<i64>(mine * Mine_W + opp * Opp_W);

			out[n].x = x;
			out[n].y = y;
			out[n].score = s;
			++n;
		}
	}

	if (n == 0)
	{
		i16 cx = SIZE / 2, cy = SIZE / 2;
		if (bit_at(cx, cy) == 2)	// 空盘:下天元
		{
			out[0].x = cx;
			out[0].y = cy;
			return 1;
		}
		return 0;
	}

	i16 keep = (n < limit) ? n : limit;

	for (i16 i = 0; i < keep; ++i)	// 可以改递归分治
	{
		i16 best = i;
		for (i16 j = i + 1; j < n; ++j)
		{
			if (out[j].score > out[best].score) best = j;
		}
		if (best != i)
		{
			Move t = out[i];
			out[i] = out[best];
			out[best] = t;
		}
	}

	return keep;
}
// 下一次改, 智能判断留多少, 可以每层留固定比例
//			再加根据搜索层数留比例
