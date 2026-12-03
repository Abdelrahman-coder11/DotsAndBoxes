CC     = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -g
LDLIBS = -pthread
OUTPUT = dotsandboxes
OBJS   = main.o game.o board.o bot.o net.o netgame.o

all: $(OUTPUT)

$(OUTPUT): $(OBJS)
	$(CC) -o $@ $^ $(LDLIBS)

main.o: main.c game.h bot.h netgame.h
	$(CC) $(CFLAGS) -c $< -o $@
game.o: game.c game.h board.h bot.h
	$(CC) $(CFLAGS) -c $< -o $@
board.o: board.c board.h
	$(CC) $(CFLAGS) -c $< -o $@
bot.o: bot.c bot.h board.h
	$(CC) $(CFLAGS) -c $< -o $@
net.o: net.c net.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@
netgame.o: netgame.c netgame.h board.h net.h
	$(CC) $(CFLAGS) -pthread -c $< -o $@

.PHONY: all clean
clean:
	rm -f $(OBJS) $(OUTPUT)
