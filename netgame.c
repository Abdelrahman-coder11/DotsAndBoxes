#define _POSIX_C_SOURCE 200809L
#include "netgame.h"

#include "board.h"
#include "net.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define STARS "*****************************************************************************"

/* ---- State shared by the main thread and the receiver thread. ----
   EVERYTHING below (board, turn, quit, and printing) is protected by `lock`. */
static Board g_board;
static int g_turn;                  /* 0 = A, 1 = B */
static int g_quit;                  /* peer left or stdin closed */
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_turn_cv = PTHREAD_COND_INITIALIZER;

static int g_fd;                    /* connected socket */
static int g_me;                    /* 0 = A (host), 1 = B (client) */

/* Caller must hold g_lock. */
static void print_state(void) {
    printf("%s\n", STARS);
    printf("Player A score: %d\n", g_board.score[0]);
    printf("Player B score: %d\n", g_board.score[1]);
    printf("%s\n", STARS);
    board_print(&g_board);
    fflush(stdout);
}

/* Receiver thread: reads the opponent's moves and applies them. */
static void *receiver(void *arg) {
    (void)arg;
    char line[128];

    while (net_recv_line(g_fd, line, sizeof line) >= 0) {
        int r1, c1, r2, c2;
        if (sscanf(line, "MOVE %d %d %d %d", &r1, &c1, &r2, &c2) != 4)
            continue;

        pthread_mutex_lock(&g_lock);
        int opp = 1 - g_me;
        int idx = board_line_from_dots(r1, c1, r2, c2);
        /* accept only a legal move, and only on the opponent's turn */
        if (g_turn == opp && idx >= 0 && !board_is_drawn(&g_board, idx)) {
            printf("\nPlayer %c plays: %d %d %d %d\n", 'A' + opp, r1, c1, r2, c2);
            if (board_apply_move(&g_board, idx, opp) == 0)
                g_turn = g_me;                /* no box: turn passes to us */
            print_state();
            if (!board_is_full(&g_board) && g_turn == g_me)
                printf("It's your turn!\n");
            fflush(stdout);
        }
        pthread_cond_broadcast(&g_turn_cv);
        pthread_mutex_unlock(&g_lock);
    }

    pthread_mutex_lock(&g_lock);
    g_quit = 1;
    pthread_cond_broadcast(&g_turn_cv);
    pthread_mutex_unlock(&g_lock);
    return NULL;
}

static void play(void) {
    board_init(&g_board);
    g_turn = 0;
    g_quit = 0;

    printf("You are Player %c.\n", 'A' + g_me);
    pthread_mutex_lock(&g_lock);
    printf("%s\n", STARS);
    board_print(&g_board);
    pthread_mutex_unlock(&g_lock);

    pthread_t tid;
    if (pthread_create(&tid, NULL, receiver, NULL) != 0) {
        perror("pthread_create");
        close(g_fd);
        return;
    }

    for (;;) {
        /* Sleep (no busy-waiting) until it is our turn or the game is over. */
        pthread_mutex_lock(&g_lock);
        if (g_turn != g_me && !g_quit && !board_is_full(&g_board))
            printf("Waiting for Player %c...\n", 'A' + (1 - g_me));
        fflush(stdout);
        while (!g_quit && !board_is_full(&g_board) && g_turn != g_me)
            pthread_cond_wait(&g_turn_cv, &g_lock);
        int done = g_quit || board_is_full(&g_board);
        pthread_mutex_unlock(&g_lock);
        if (done) break;

        /* Never hold the lock while blocked on the keyboard, otherwise the
           receiver could not apply incoming moves (deadlock). */
        char buf[128], extra;
        int r1, c1, r2, c2;
        printf("Player %c's turn. Enter the row and column of the first dot "
               "(e.g., A0 -> 0 0) and second dot: \n", 'A' + g_me);
        fflush(stdout);
        if (fgets(buf, sizeof buf, stdin) == NULL) {
            pthread_mutex_lock(&g_lock);
            g_quit = 1;
            pthread_mutex_unlock(&g_lock);
            break;
        }
        if (sscanf(buf, " %d %d %d %d %c", &r1, &c1, &r2, &c2, &extra) != 4) {
            printf("Invalid input. Enter four numbers: row1 col1 row2 col2.\n");
            continue;
        }
        int idx = board_line_from_dots(r1, c1, r2, c2);
        if (idx < 0) {
            printf("Invalid move. Dots must be adjacent (rows 0-%d, columns 0-%d).\n",
                   ROWS, COLS);
            continue;
        }

        pthread_mutex_lock(&g_lock);
        if (g_quit || g_turn != g_me) {        /* peer left while we typed */
            pthread_mutex_unlock(&g_lock);
            continue;
        }
        if (board_is_drawn(&g_board, idx)) {
            pthread_mutex_unlock(&g_lock);
            printf("That line is already drawn. Choose another.\n");
            continue;
        }
        char msg[64];
        snprintf(msg, sizeof msg, "MOVE %d %d %d %d", r1, c1, r2, c2);
        if (net_send_line(g_fd, msg) < 0) g_quit = 1;
        if (board_apply_move(&g_board, idx, g_me) == 0)
            g_turn = 1 - g_me;
        print_state();
        pthread_mutex_unlock(&g_lock);
    }

    shutdown(g_fd, SHUT_RDWR);          /* unblocks the receiver's read() */
    pthread_join(tid, NULL);
    close(g_fd);

    pthread_mutex_lock(&g_lock);
    if (board_is_full(&g_board)) {
        printf("\n=== GAME OVER ===\n");
        printf("Player A: %d boxes\nPlayer B: %d boxes\n",
               g_board.score[0], g_board.score[1]);
        if (g_board.score[0] > g_board.score[1]) printf("Winner: Player A!\n");
        else if (g_board.score[1] > g_board.score[0]) printf("Winner: Player B!\n");
        else printf("It's a draw!\n");
    } else {
        printf("\nConnection closed before the game finished.\n");
    }
    pthread_mutex_unlock(&g_lock);
}

int netgame_host(int port) {
    g_me = 0;
    g_fd = net_listen_accept(port);
    if (g_fd < 0) return 1;
    play();
    return 0;
}

int netgame_join(const char *host, const char *port) {
    g_me = 1;
    g_fd = net_connect(host, port);
    if (g_fd < 0) return 1;
    play();
    return 0;
}

void netgame_menu(void) {
    char buf[64], host[64], port[16];

    printf("1. Host a game (you are Player A)\n2. Join a game (you are Player B)\nChoice: ");
    fflush(stdout);
    if (!fgets(buf, sizeof buf, stdin)) return;
    int choice = atoi(buf);
    if (choice != 1 && choice != 2) { printf("Invalid choice.\n"); return; }

    printf("Port (e.g. 5555): ");
    fflush(stdout);
    if (!fgets(port, sizeof port, stdin)) return;
    port[strcspn(port, "\r\n")] = '\0';
    int p = atoi(port);
    if (p < 1024 || p > 65535) { printf("Invalid port (use 1024-65535).\n"); return; }

    if (choice == 1) {
        netgame_host(p);
    } else {
        printf("Host IP address: ");
        fflush(stdout);
        if (!fgets(host, sizeof host, stdin)) return;
        host[strcspn(host, "\r\n")] = '\0';
        netgame_join(host, port);
    }
}
