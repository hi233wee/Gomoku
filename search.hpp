#pragma once

#include "board_score.hpp"
#include "gen_moves.hpp"
#include "tt.hpp"
#include "hash.hpp"
#include "try_move.hpp"
#include "TIME.hpp"

constexpr i64 INF = LLONG_MAX >> 2;

inline i16 ttx = -1;
inline i16 tty = -1;	// 置换表手


template <cui16 SIZE>	// 前置声明: search_move 要递归
inline i64 negamax(ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply);


template <cui16 SIZE>	// 搜一手, 返回是否剪枝
inline bool search_move(ui8(&board)[SIZE][SIZE], ui8 me, i64& alpha, i64& beta,
	ui8 depth, ui8 ply, i16 x, i16 y, Move& best, bool& nobigger, bool pvs)
{
	if (board[y][x]) { return false; }		// 已经有子就不搜

	board[y][x] = me;

	if (check_win(x, y, me))
	{
		board[y][x] = 0;
		best.score = INF - ply; best.x = x; best.y = y;
		return true;						// 早点赢好
	}

	do_move<SIZE>(board, x, y, me);

	i64 v;
	if (!pvs)								// 这一层的第一手: 全窗口
	{
		v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
			-beta, -alpha, depth - 1, ply + 1);
	}
	else									// 后面的手: 空窗口试探, 需要再全窗口重搜
	{
		v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
			-alpha - 1, -alpha, depth - 1, ply + 1);
		if (v > alpha && v < beta)
		{
			v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
				-beta, -alpha, depth - 1, ply + 1);
		}
	}

	undo_move<SIZE>(board, x, y, me);

	if (v > best.score) { best.score = v; best.x = x; best.y = y; }
	if (v > alpha) { alpha = v; nobigger = false; }
	if (alpha >= beta) { return true; }		// 剪枝

	return false;
}


template <cui16 SIZE>	// 最佳手优先: 置换表那手先搜
inline bool put_first(Move(&list)[SIZE * SIZE], i16 n, ui8(&board)[SIZE][SIZE], ui8 me,
	i64& alpha, i64& beta, ui8 depth, ui8 ply, Move& best, bool& nobigger, bool& pvs)
{
	if (TTEntry* entry = tt_probe(g_key); entry && entry->depth >= depth)	// 查表
	{
		if (entry->flag == TT_EXACT) { best.score = entry->score; best.x = entry->mx; best.y = entry->my; return true; }
		if (entry->flag == TT_LOWER) { alpha = std::max(alpha, entry->score); }
		if (entry->flag == TT_UPPER) { beta  = std::min( beta, entry->score); }
		if (alpha >= beta) { best.score = entry->score; best.x = entry->mx; best.y = entry->my; return true; }

		ttx = entry->mx;
		tty = entry->my;

		if (search_move<SIZE>(board, me, alpha, beta, depth, ply, ttx, tty, best, nobigger, pvs)) { return true; }
		pvs = true;
	}
	else { ttx = tty = -1; }

	return false;
}


template <cui16 SIZE>	// 极大极小搜索, 每层以 me 的视角
inline i64 negamax(ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply)
{
	if (depth == 0) { return g_board_val[me] - g_board_val[me == 1 ? 2 : 1]; }

	Move list[SIZE * SIZE];
	i16 n = gen_moves<SIZE>(board, me, depth + 2, list);
	if (n <= 0) { return 0; }

	Move best;  best.score = -INF + ply;	// 初始成必败, 否则全负分时不会更新
	bool nobigger = true;
	bool pvs = false;						// 这一层还没搜过手 -> 第一手用全窗口

	if (put_first<SIZE>(list, n, board, me, alpha, beta, depth, ply, best, nobigger, pvs)) { return best.score; }

	if (over_time()) { return 0; }

	for (i16 i = 0; i < n; ++i)
	{
		if (list[i].x == ttx && list[i].y == tty) { continue; }

		if (search_move<SIZE>(board, me, alpha, beta, depth, ply, list[i].x, list[i].y, best, nobigger, pvs)) { break; }
		pvs = true;
	}

	tt_store(TTEntry{ g_key, best.score, depth, best.x, best.y,
		nobigger ? TT_UPPER : best.score >= beta ? TT_LOWER : TT_EXACT });

	return best.score;
}
