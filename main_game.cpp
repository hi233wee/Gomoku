#include <iostream>
#include <cstring>

#include "TYPE.hpp"
// SIZE 在这里面


bool check_win(i16 x, i16 y, ui8 me);   // 有人要用

#include "GUI.hpp"
#include "TEXT.hpp"
#include "AI.hpp"


static ui16 step_x[SIZE * SIZE] = { 0 };
static ui16 step_y[SIZE * SIZE] = { 0 };
static ui16 step_count = 0;
static ui8 me = 0;              // 0 黑 , 1 白 , 2 空
static ui8 winner = 0;          // 0 没结束, 1 黑, 2 白, 3 平


int main()
{
    g_window = get_window();
	load_font();
    init_AI();
   
    while (g_window.isOpen())
    {
        while (auto event = g_window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) { g_window.close(); }

            if (auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
            {
                // 下棋
                if (mouse->button == sf::Mouse::Button::Left)
                {
                    i16 gx = static_cast<i16>(std::round((mouse->position.x - OFFSET) / static_cast<double>(CELL)));
                    i16 gy = static_cast<i16>(std::round((mouse->position.y - OFFSET) / static_cast<double>(CELL)));

                    if (!winner)
                    {
                        if (gx >= 0 && gx < SIZE && gy >= 0 && gy < SIZE && bit_at(gx, gy) == 2)
                        {
							bit_put(gx, gy, me);
                            step_x[step_count] = gx;
                            step_y[step_count] = gy;
                            ++step_count;
                            if (check_win(gx, gy, me)) { winner = me + 1; }
                            me ^= 1;
                        }
                    }

                    if (gx == SIZE + 1) // 大概率不改界面了
                    {
                        // 重置
                        if (gy == 2)
                        {
                            memset( board, 0, sizeof(board));
                            memset(step_x, 0, sizeof(step_x));
                            memset(step_y, 0, sizeof(step_y));
                            step_count = me = winner = 0;
                        }

                        // 撤销
						if (gy == 4)
						{
                            if (step_count > 0)
                            {
                                --step_count;
								bit_del(step_x[step_count], step_y[step_count]);
								me ^= 1;
                                winner = 0;
                            }
						}

                        // AI
					    if (gy == 6 && !winner)
						{
                            sf::Vector2u ai_move = AI(me);
                            bit_put(ai_move.x, ai_move.y, me);
                            step_x[step_count] = ai_move.x;
                            step_y[step_count] = ai_move.y;
                            ++step_count;
                            if (check_win(ai_move.x, ai_move.y, me)) { winner = me + 1; }
                            me ^= 1;
                        }
                    }

					if (step_count >= SIZE * SIZE) { winner = 3; } // 平局
                }
            }
        }

        draw_screen();

        auto mousePos = sf::Mouse::getPosition(g_window);
        i16 gx = static_cast<i16>(std::round((mousePos.x - OFFSET) / static_cast<double>(CELL)));
        i16 gy = static_cast<i16>(std::round((mousePos.y - OFFSET) / static_cast<double>(CELL)));
        if (!winner && gx >= 0 && gx < SIZE && gy >= 0 && gy < SIZE && bit_at(gx, gy) == 2)
        {
            draw_stone(gx, gy, me);
        }

        if (winner)
        {
            draw_text(winner == 3 ? "Draw!" : winner == 1 ? "Black wins!" : "White wins!");
        }

        g_window.display();
    }

    return 0;
}


bool check_win(i16 x, i16 y, ui8 me)
{
    for (i16 d = 0; d < 4; ++d)
    {
        i16 n = 1;

        for (i16 k = 1; k < 5; ++k)
        {
            i16 nx = x + g_dirs[d][0] * k;
            i16 ny = y + g_dirs[d][1] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) { break; }
            if (bit_at(nx, ny) != me) { break; }
            ++n;
        }
        for (i16 k = 1; k < 5; ++k)
        {
            i16 nx = x - g_dirs[d][0] * k;
            i16 ny = y - g_dirs[d][1] * k;
            if (nx < 0 || nx >= SIZE || ny < 0 || ny >= SIZE) { break; }
            if (bit_at(nx, ny) != me) { break; }
            ++n;
        }

        if (n >= 5) { return true; }
    }

    return false;
}
// 可以把交互放在一个头
