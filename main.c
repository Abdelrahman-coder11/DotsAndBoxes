#include "bot.h"
#include "game.h"
#include "netgame.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int main(int argc, char **argv) {
    srand((unsigned)time(NULL));

    if (argc == 3 && strcmp(argv[1], "--selftest") == 0) {
        game_selftest(atoi(argv[2]));
        return EXIT_SUCCESS;
    }
    /* Direct network launch (handy for testing):
       ./dotsandboxes --host <port>   |   ./dotsandboxes --join <ip> <port> */
    if (argc == 3 && strcmp(argv[1], "--host") == 0)
        return netgame_host(atoi(argv[2]));
    if (argc == 4 && strcmp(argv[1], "--join") == 0)
        return netgame_join(argv[2], argv[3]);

    for (;;) {
        char buf[32];
        printf("\n=== DOTS AND BOXES ===\n1. Two players\n2. Play against the bot\n"
               "3. Play over the network\n4. Quit\nChoice: ");
        fflush(stdout);
        if (!fgets(buf, sizeof buf, stdin)) break;
        int choice = atoi(buf);
        if (choice == 1) game_run(MODE_TWO_PLAYER);
        else if (choice == 2) game_run(MODE_VS_BOT);
        else if (choice == 3) netgame_menu();
        else if (choice == 4) break;
        else printf("Invalid choice.\n");
    }
    bot_cleanup();
    return EXIT_SUCCESS;
}
