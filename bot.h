#ifndef BOT_H
#define BOT_H

#include "board.h"

/* Hard bot: returns the line (0..NUM_LINES-1) it wants to draw. Always an
   undrawn line as long as the board is not full. */
int bot_choose_move(const Board *b);

/* Frees the bot's transposition table (call once before exiting). */
void bot_cleanup(void);

#endif /* BOT_H */
