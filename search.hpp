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


template <cui16 SIZE>	// search_move 要用
inline i64 negamax(ui8(&board)[SIZE][SIZE], ui8 me, i64 alpha, i64 beta, ui8 depth, ui8 ply);


template <cui16 SIZE>	// 搜一手, 返回是否剪枝
inline bool search_move(ui8(&board)[SIZE][SIZE], ui8 me, i64& alpha, i64& beta, ui8 depth, ui8 ply,
	i16 x, i16 y, Move& best, bool& nobigger, bool pvs)
{
	if (board[y][x]) { return false; }

	board[y][x] = me;

	if (check_win(x, y, me))
	{
		board[y][x] = 0;
		best.score = INF - ply;
		best.x = x;
		best.y = y;
		return true;	// 早点赢好
	}

	do_move<SIZE>(board, x, y, me);

	i64 v;
	if (!pvs)	// 第一手全窗，空窗白搜
	{
		v = -negamax<SIZE>(board, me == 1 ? 2 : 1,
			-beta, -alpha, depth - 1, ply + 1);
	}
	else        // 空窗口试探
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


template <cui16 SIZE>	// 最佳手优先
inline bool put_first(Move(&list)[SIZE * SIZE], i16 n,
	ui8(&board)[SIZE][SIZE], ui8 me, i64& alpha, i64& beta, ui8 depth, ui8 ply,
	Move& best, bool& nobigger, bool& pvs)
{
	if (TTEntry* entry = tt_probe(g_key); entry && entry->depth >= depth)	// 查表
	{
		ttx = entry->mx;
		tty = entry->my;

		if (entry->flag == TT_EXACT)
		{
			best.score = entry->score;
			best.x = ttx;
			best.y = tty;
			return true;
		}
		if (entry->flag == TT_LOWER) { alpha = std::max(alpha, entry->score); }
		if (entry->flag == TT_UPPER) { beta  = std::min( beta, entry->score); }
		if (alpha >= beta)
		{
			best.score = entry->score;
			best.x = ttx;
			best.y = tty;
			return true;
		}

		if (search_move<SIZE>(board, me, alpha, beta, depth, ply,
			ttx, tty, best, nobigger, pvs)) { return true; }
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
	bool pvs = false;

	if (put_first<SIZE>(list, n,
		board, me, alpha, beta, depth, ply,
		best, nobigger, pvs)) { return best.score; }

	if (over_time()) { return 0; }

	for (i16 i = 0; i < n; ++i)
	{
		if (list[i].x == ttx && list[i].y == tty) { continue; }

		if (search_move<SIZE>(board, me, alpha, beta, depth, ply,
			list[i].x, list[i].y, best, nobigger, pvs)) { break; }
		pvs = true;
	}

	// best.score <= alpha: 搜完得到上界, 子节点剪枝会返回 -alpha 的值
	//				   又因为会改 alpha, 所以用 nobigger
	// best.score >=  beta: 剪枝了, 得到下界
	// 
	// alpha < best.score < beta: 搜完得到精确值
	tt_store(TTEntry{ g_key, best.score, depth, best.x, best.y,
		nobigger ? TT_UPPER : best.score >= beta ? TT_LOWER : TT_EXACT });

	return best.score;
}
// alpha : 我能得到的分数下界
//  beta : 对手能让我得到的分数上界
// 剪枝: 如果 alpha >= beta, 说明对手在之前有更好的选择
// 
// negamax : me 在 depth 手后能得到最的分

// 我试了很多, 发现加 killer 反而更慢, 就去掉了
