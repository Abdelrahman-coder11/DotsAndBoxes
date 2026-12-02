#include "bot.h"
#include "game.h"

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

    for (;;) {
        char buf[32];
        printf("\n=== DOTS AND BOXES ===\n1. Two players\n2. Play against the bot\n3. Quit\nChoice: ");
        fflush(stdout);
        if (!fgets(buf, sizeof buf, stdin)) break;
        int choice = atoi(buf);
        if (choice == 1) game_run(MODE_TWO_PLAYER);
        else if (choice == 2) game_run(MODE_VS_BOT);
        else if (choice == 3) break;
        else printf("Invalid choice.\n");
    }
    bot_cleanup();
    return EXIT_SUCCESS;
}
