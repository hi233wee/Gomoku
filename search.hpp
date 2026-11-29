#pragma once

#include "board_score.hpp"
#include "gen_moves.hpp"
#include "tt.hpp"
#include "hash.hpp"
#include "try_move.hpp"
#include "TIME.hpp"

constexpr i64 INF = LLONG_MAX >> 2;

template <cui16 SIZE>	// 前置声明: do_search 要递归
inline i64 negamax(ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply);

inline i16* killerx[2] = { nullptr };
inline i16* killery[2] = { nullptr };	// 上次该深度造成剪枝的
inline i16 ttx = -1;
inline i16 tty = -1;	// 置换表手


template <cui8 D>	// 初始化
inline void init_killer()
{
	killerx[0] = new i16[D]();
	killerx[1] = new i16[D]();
	killery[0] = new i16[D]();
	killery[1] = new i16[D]();
	for (i16 i = 0; i < D; ++i) { killerx[0][i] = killerx[1][i] = killery[0][i] = killery[1][i] = -1; }
}


template <cui16 SIZE>	// 进行搜索, 返回是否剪枝
inline i64 do_search(ui8(&board)[SIZE][SIZE], ui8 me, i64& alpha, i64& beta, ui8 depth, ui8 ply, i16 x, i16 y, Move& best, bool& nobigger)
{
	if (board[y][x]) { return false; }	// 已经有子就不搜
	board[y][x] = me;

	if (check_win(x, y, me))
	{
		board[y][x] = 0;
		best.score = INF - ply; best.x = x; best.y = y;
		return true;
	}

	do_move<SIZE>(board, x, y, me);

	i64 v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
		-alpha - 1, -alpha, depth - 1, ply + 1);	// 试探
	if (v > alpha && v < beta)
	{
		v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
			-beta, -alpha, depth - 1, ply + 1);
	}

	undo_move<SIZE>(board, x, y, me);

	if (v > best.score) { best.score = v; best.x = x; best.y = y; }
	if (v > alpha) { alpha = v; nobigger = false; }
	if (alpha >= beta)	// 不知道要不要返回 beta
	{
		if (x != killerx[0][depth] || y != killery[0][depth])
		{
			killerx[1][depth] = killerx[0][depth];
			killery[1][depth] = killery[0][depth];
			killerx[1][depth] = x;
			killery[1][depth] = y;
		}
		return true;
	}
	
	return false;
}


template <cui16 SIZE>	// 最佳手优先
inline bool put_first(Move(&list)[SIZE * SIZE], i16 n, ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply, Move& best, bool& nobigger)
{
	if (TTEntry* entry = tt_probe(g_key); entry && entry->depth >= depth)	// 查表
	{
		if (entry->flag == TT_EXACT) { best.score = entry->score; best.x = entry->mx; best.y = entry->my; return true; }
		if (entry->flag == TT_LOWER) { alpha = std::max(alpha, entry->score); }
		if (entry->flag == TT_UPPER) {  beta = std::min( beta, entry->score); }
		if (alpha >= beta) { best.score = entry->score; best.x = entry->mx; best.y = entry->my; return true; }

		ttx = entry->mx;
		tty = entry->my;

		if (do_search<SIZE>(board, me, alpha, beta, depth, ply, ttx, tty, best, nobigger)) { return true; };
	}
	else { ttx = tty = -1; }

	if (killerx[0][depth] >= 0 && board[killery[0][depth]][killerx[0][depth]] == 0
		&& (killerx[0][depth] != ttx || killery[0][depth] != tty))
	{
		if (do_search<SIZE>(board, me, alpha, beta, depth, ply, killerx[0][depth], killery[0][depth], best, nobigger)) { return true; };
	}
	if (killerx[1][depth] >= 0 && board[killery[1][depth]][killerx[1][depth]] == 0
		&& (killerx[1][depth] != ttx || killery[1][depth] != tty))
	{
		if (do_search<SIZE>(board, me, alpha, beta, depth, ply, killerx[1][depth], killery[1][depth], best, nobigger)) { return true; };
	}

	return false;
}


template <cui16 SIZE>	// 极大极小搜索, 每层以 me 的视角
inline i64 negamax(ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply)
{
	if (depth == 0) { return g_board_val[me] - g_board_val[me == 1 ? 2 : 1]; }

	Move list[SIZE * SIZE];
	i16 n = gen_moves<SIZE>(board, me, depth + 2, list);
	if (n <= 0) { return 0; }

	Move best;  best.score = -INF + ply;   // 初始成必败, 否则全负分时不会更新, 会存 (0,0) 假条目
	bool nobigger = true;
	
	if (put_first<SIZE>(list, n, board, me, alpha, beta, depth, ply, best, nobigger)) { return best.score; };

	if (over_time()) { return 0; }

	for (i16 i = 0; i < n; ++i)
	{
		if (list[i].x == ttx && list[i].y == tty) { continue; }
		if (list[i].x == killerx[0][depth] && list[i].y == killery[0][depth]) { continue; }
		if (list[i].x == killerx[1][depth] && list[i].y == killery[1][depth]) { continue; }

		if (do_search<SIZE>(board, me, alpha, beta, depth, ply, list[i].x, list[i].y, best, nobigger)) { break; };
	}

Store:
	tt_store(TTEntry{ g_key, best.score, depth, best.x, best.y,
		nobigger ? TT_UPPER : best.score >= beta ? TT_LOWER : TT_EXACT });
	// bestv <= alpha: 搜完得到上界, 子节点剪枝会返回 -alpha 的值
	//				   又因为会改 alpha, 所以用 nobigger
	// bestv >=  beta: 剪枝了, 得到下界
	// 
	// alpha < bestv < beta: 搜完得到精确值

	return best.score;
}
// alpha : 我能得到的分数下界
//  beta : 对手能让我得到的分数上界
// 剪枝: 如果 alpha >= beta, 说明对手在之前有更好的选择
// 
// negamax : me 在 depth 手后能得到最大的分
