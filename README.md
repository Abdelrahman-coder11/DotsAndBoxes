# Dots and Boxes - Sprint 2 (hard bot)

Build: `make`   Run: `./dotsandboxes`   Clean: `make clean`
Self-test: `./dotsandboxes --selftest 100` (bot vs random player)

Menu: 1 = two players, 2 = play against the bot (you are A, bot is B), 3 = quit.
Move = row/column of first dot, then of the second (adjacent) dot, e.g. `0 4 0 3`.

Files: board.h/.c (board, box detection, helpers for the bot), bot.h/.c (hard bot),
game.h/.c (turn loop, menu modes, validation, scores, winner), main.c, Makefile.

## Bot strategy
- More than 16 lines left: take any completable box; else a random safe line (no 3-sided box created);
  else the sacrifice that gives away the fewest boxes.
- 16 or fewer lines left: exact negamax with a transposition table keyed by the 49-bit line mask.
  It includes declining the end of a chain (double-dealing), so endgame play is optimal.

## Complexity (L = 49 lines, B = 20 boxes, k = lines left)
- Does a move complete a box: O(1). Apply move: O(1). Scan for safe moves: O(L).
- Sacrifice evaluation: O(L * B * passes), at most O(L * B^2).
- Endgame solver: O(2^k * L) time (each subset of remaining lines solved once), O(2^k) memory.
  k <= 16 gives about 65k states, milliseconds per move. Limit 20 took ~11 s per game, so 16 was chosen.

## Testing / debugging
    valgrind --leak-check=full --show-leak-kinds=all ./dotsandboxes --selftest 2
    gdb ./dotsandboxes   # break bot_choose_move ; run ; bt ; print/x b->lines
Self-test result (my sandbox): 100 games, 100 wins for the bot, 0 losses, 0 draws.

## Alpine autostart (no login)
Build inside Alpine (`apk add build-base make gdb`), copy to /usr/local/bin/dotsandboxes, create
/usr/local/bin/autogame:
    #!/bin/sh
    while true; do /usr/local/bin/dotsandboxes; done
chmod +x it and set in /etc/inittab:
    tty1::respawn:/sbin/getty -n -l /usr/local/bin/autogame 38400 tty1

## Sprint 3 - network play + multithreading
Menu option 3, or directly: `./dotsandboxes --host 5555` and `./dotsandboxes --join <host-ip> 5555`.
Player A = host (moves first), Player B = joining client. Only moves (`MOVE r1 c1 r2 c2`) travel over TCP;
each side keeps its own board and applies the same rules, so both boards stay identical.

- net.h/.c: TCP layer (socket, bind, listen, accept, connect, line send/receive).
- netgame.h/.c: game session. A receiver thread applies the opponent's moves while the main thread reads
  the local keyboard. A mutex protects the board, turn and printing; a condition variable lets the main thread
  sleep until it is its turn (no busy-waiting). The lock is never held while blocked on fgets (avoids deadlock).
  shutdown() at the end unblocks the receiver so pthread_join returns.
- Debugging: `valgrind --leak-check=full ./dotsandboxes --host 5555`, `valgrind --tool=helgrind ...` (races),
  gdb `info threads`, `thread 2`, `bt`.
