#include "bot.h"

#include <stdlib.h>

/* Hard bot:
   - Opening (> SOLVE_LIMIT lines left): take any box, else play a random safe
     line (one that does not create a 3-sided box), else make the cheapest
     sacrifice.
   - Endgame (<= SOLVE_LIMIT lines left): exact negamax with a transposition
     table. It can decline the end of a chain (double-dealing). */

#define SOLVE_LIMIT 16
#define TT_BITS 21
#define TT_SIZE (1u << TT_BITS)

static LineMask *ttKey = NULL;
static signed char *ttVal = NULL;

static void tt_init(void) {
    if (ttKey) return;
    ttKey = calloc(TT_SIZE, sizeof *ttKey);
    ttVal = calloc(TT_SIZE, sizeof *ttVal);
    if (!ttKey || !ttVal) {            /* no memory: search still works, just slower */
        free(ttKey); free(ttVal); ttKey = NULL; ttVal = NULL;
    }
}

void bot_cleanup(void) {
    free(ttKey); free(ttVal);
    ttKey = NULL; ttVal = NULL;
}

static unsigned tt_slot(LineMask m) {
    return (unsigned)((m * 0x9E3779B97F4A7C15ULL) >> (64 - TT_BITS));
}

static int is_drawn(LineMask m, int line) { return (int)((m >> line) & 1); }

/* boxes completed if `line` is drawn on `lines` */
static int completes(LineMask lines, int line) {
    LineMask nm = lines | (((LineMask)1) << line);
    int n = 0;
    for (int i = 0; i < 2; i++) {
        int bx = board_line_box(line, i);
        if (bx >= 0 && board_box_sides(nm, bx) == 4) n++;
    }
    return n;
}

/* Best (boxes for player to move - boxes for opponent) from here. It depends
   only on which lines are drawn, so the mask is the table key. */
static int solve(LineMask lines) {
    if (lines == FULL_MASK) return 0;
    LineMask key = lines | (((LineMask)1) << 63);
    unsigned s = 0;
    if (ttKey) {
        s = tt_slot(lines);
        if (ttKey[s] == key) return ttVal[s];
    }
    int best = -1000;
    for (int l = 0; l < NUM_LINES; l++) {
        if (is_drawn(lines, l)) continue;
        int n = completes(lines, l);
        LineMask nm = lines | (((LineMask)1) << l);
        int v = n ? n + solve(nm) : -solve(nm);
        if (v > best) best = v;
    }
    if (ttKey) { ttKey[s] = key; ttVal[s] = (signed char)best; }
    return best;
}

static int solver_move(const Board *b) {
    int best = -1000, bestLine = -1;
    for (int l = 0; l < NUM_LINES; l++) {
        if (board_is_drawn(b, l)) continue;
        int n = completes(b->lines, l);
        LineMask nm = b->lines | (((LineMask)1) << l);
        int v = n ? n + solve(nm) : -solve(nm);
        if (v > best) { best = v; bestLine = l; }
    }
    return bestLine;
}

static int creates_third_side(const Board *b, int line) {
    LineMask nm = b->lines | (((LineMask)1) << line);
    for (int i = 0; i < 2; i++) {
        int bx = board_line_box(line, i);
        if (bx >= 0 && board_box_sides(nm, bx) == 3) return 1;
    }
    return 0;
}

/* boxes the opponent could grab greedily after we draw `line` */
static int sacrifice_cost(const Board *b, int line) {
    LineMask m = b->lines | (((LineMask)1) << line);
    int given = 0, progress = 1;
    while (progress) {
        progress = 0;
        for (int bx = 0; bx < NUM_BOXES; bx++) {
            if (board_box_sides(m, bx) != 3) continue;
            LineMask missing = board_box_mask(bx) & ~m;
            for (int l = 0; l < NUM_LINES; l++)
                if ((missing >> l) & 1) { m |= ((LineMask)1) << l; break; }
            given++; progress = 1;
        }
    }
    return given;
}

int bot_choose_move(const Board *b) {
    int left = 0;
    for (int l = 0; l < NUM_LINES; l++) left += !board_is_drawn(b, l);

    if (left <= SOLVE_LIMIT) {
        tt_init();
        return solver_move(b);
    }

    for (int l = 0; l < NUM_LINES; l++)               /* 1. take a box */
        if (!board_is_drawn(b, l) && completes(b->lines, l)) return l;

    int safe[NUM_LINES], ns = 0;                       /* 2. random safe line */
    for (int l = 0; l < NUM_LINES; l++)
        if (!board_is_drawn(b, l) && !creates_third_side(b, l)) safe[ns++] = l;
    if (ns > 0) return safe[rand() % ns];

    int bestLine = -1, bestCost = 1000;                /* 3. cheapest sacrifice */
    for (int l = 0; l < NUM_LINES; l++) {
        if (board_is_drawn(b, l)) continue;
        int cost = sacrifice_cost(b, l);
        if (cost < bestCost) { bestCost = cost; bestLine = l; }
    }
    return bestLine;
}
