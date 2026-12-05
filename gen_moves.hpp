#pragma once

#include "GLOBAL.hpp"
#include "point_score.hpp"

#include <algorithm>
#include <bit>


// 五格模版 (贴边截断)
struct Mask5Table
{
    ui64 v[SIZE] = {};

    constexpr Mask5Table()
    {
        for (i16 x = 0; x < SIZE; ++x)
            for (i16 i = (x > 1 ? x - 2 : 0); i <= (x < SIZE - 2 ? x + 2 : SIZE - 1); ++i)
                v[x] |= (1ull << i);
    }
};
inline constexpr Mask5Table g_mask5;


// 生成候选位图
inline void gen_cand(ui64(&cand)[SIZE])
{
	for (i16 y = 0; y < SIZE; ++y)	// 有子的地方把五格模版铺进上下五行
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
}	// 可以在 do_move 那不撤销更新


// 候选点生成
inline i16 gen_moves(ui8 me, cui16 limit, Move (&out)[SIZE * SIZE])
{
	ui64 cand[SIZE] = {};
	ui64 score[SIZE * SIZE] = {};

	gen_cand(cand);

	i16 n = 0;

	for (i16 y = 0; y < SIZE; ++y)
	{
		ui64 bits = cand[y] & ~(board[0][y] | board[1][y]);	// 只留空格

		while (bits)
		{
			i16 x = static_cast<i16>(std::countr_zero(bits));
			bits &= bits - 1;

			i64 mine = empty_val[me][y * SIZE + x];
			i64 opp  = empty_val[me ^ 1][y * SIZE + x];

			i64 s;
			if (mine >= S_5) { s = S_5 << 7; }	// 防止去堵 4
			else if (opp <= S_5 && mine >= S_O4) { s = S_O4 << 7; }
			else { s = static_cast<i64>(mine * Mine_W + opp * Opp_W); }

			out[n].x = x;
			out[n].y = y;
			score[n] = s;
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
			if (score[j] > score[best]) { best = j; }
		}
		if (best != i)
		{
			Move t = out[i];
			out[i] = out[best];
			out[best] = t;
			score[best] = score[i];
		}
	}

	return keep;
}
// 下一次改, 智能判断留多少, 可以每层留固定比例
//			再加根据搜索层数留比例
