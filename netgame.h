#ifndef NETGAME_H
#define NETGAME_H

/* Network game: Player A = host (moves first), Player B = joining client.
   Returns 0 on normal finish, nonzero on connection setup failure. */
int netgame_host(int port);
int netgame_join(const char *host, const char *port);

/* Interactive helper used by the main menu: asks host/join, IP and port. */
void netgame_menu(void);

#endif /* NETGAME_H */
