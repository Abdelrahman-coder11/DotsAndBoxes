#ifndef GAME_H
#define GAME_H

#define MODE_TWO_PLAYER 1
#define MODE_VS_BOT     2

/* Play one complete game on the console. In MODE_VS_BOT the human is
   Player A and the hard bot is Player B. */
void game_run(int mode);

/* Hard bot (B) vs a random legal player (A), alternating who starts. */
void game_selftest(int games);

#endif /* GAME_H */
