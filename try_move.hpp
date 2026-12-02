#pragma once

#include "board_score.hpp"
#include "hash.hpp"


// 试下
inline void do_move(i16 x, i16 y, ui8 me)
{
	bit_put(x, y, me);
	g_key ^= g_z[me][y * SIZE + x];
	update_point(x, y);
}


// 撤销
inline void undo_move(i16 x, i16 y, ui8 me)
{
	ui16 place = x + y * SIZE;
	board_val[me] -= point_val[place];
	point_val[place] = 0;
	for (ui8 d = 0; d < 4; ++d) { point_levels[d][place] = LV_NONE; }

	bit_del(x, y);
	g_key ^= g_z[me][y * SIZE + x];
	update_point(x, y);	// 不会更新空的点
}