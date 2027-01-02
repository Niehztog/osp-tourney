// osp_plist.c -- <INVENTED FILENAME>. players.txt: the allow/deny list and
// the ban commands' backing store.

#include "g_local.h"

int num_names = 0;
char    pl_bname[MAX_BANS][16];
char    pl_names[MAX_BANS][16];
char    pl_pass[MAX_BANS][32];
char    pl_addr[MAX_BANS][MAX_ADDRESS];
// An entry of a referee's.  It keeps somebody out, also when player_ban makes the file a list
// of those who may come in: in v2.75 `r_ban` added them to that list.  And it stays when the
// file is read again.
static bool pl_banned[MAX_BANS];

// Whether an entry is there to keep somebody out.
static bool OSP_isBan(int i)
{
    return pl_banned[i] || !(int)gi.cvar("player_ban", "0", 0)->value;
}

static void OSP_clearEntry(int i)
{
    pl_names[i][0] = 0;
    pl_pass[i][0] = 0;
    pl_addr[i][0] = 0;
    pl_bname[i][0] = 0;
    pl_banned[i] = false;
}

// An address without the port, and without brackets.  Q2PRO has 1.2.3.4:27901 and
// [2001:db8::1]:27901, and Yamagi's server [1.2.3.4]:27901 as well.  v2.75 cut it at the first
// colon and looked no further, so that on a server of Yamagi's no address in the list was
// that of any client, and with IPv6 every client had one address: "[2001".
void OSP_plainAddress(char *out, const char *ip, size_t size)
{
    char    *port;

    if (*ip == '[') {
        Q_strlcpy(out, ip + 1, size);
        out[strcspn(out, "]")] = 0;
        return;
    }

    Q_strlcpy(out, ip, size);
    port = strchr(out, ':');
    if (port && memchr(out, '.', port - out))
        *port = 0;
}

// `filename` is the third %s of the path, i.e. player_file's value; the caller
// passes it, this function does not read the cvar itself.
// gamex86.dll: 10035260..10035529
// gamei386.so: 0006CA24..0006CD07
void OSP_loadPlayers(char *filename)
{
    char    pathbuf[MAX_OSPATH];
    FILE    *f = NULL;
    cvar_t  *gamedir;
    cvar_t  *basedir;
    cvar_t  *pbmode;
    char    addr[MAX_ADDRESS];
    int     res;
    int     i;
    int     n;

    gamedir = gi.cvar("gamedir", "tourney", 0);
    basedir = gi.cvar("basedir", ".", 0);
    pbmode = gi.cvar("player_ban", "0", 0);

    // Only what a referee has added stays.
    for (i = 0, n = 0; i < num_names; i++) {
        if (!pl_banned[i])
            continue;
        if (i != n) {
            OSP_clearEntry(n);
            Q_strlcpy(pl_names[n], pl_names[i], sizeof(pl_names[n]));
            Q_strlcpy(pl_addr[n], pl_addr[i], sizeof(pl_addr[n]));
            Q_strlcpy(pl_bname[n], pl_bname[i], sizeof(pl_bname[n]));
            pl_banned[n] = true;
            OSP_clearEntry(i);
        }
        n++;
    }
    num_names = n;
    for (; n < MAX_BANS; n++)
        OSP_clearEntry(n);

    if (gamedir && basedir) {
        if (Q_snprintf(pathbuf, sizeof(pathbuf), "%s/%s/%s", basedir->string,
                       gamedir->string, filename) >= sizeof(pathbuf)) {
            gi.dprintf("\nPlayer list path too long, no players loaded.\n\n");
            return;
        }
        f = fopen(pathbuf, "r");
        if (f) {
            if (!(int)pbmode->value)
                gi.dprintf("\nLoading player DENY list from: \"%s\"\n", filename);
            else
                gi.dprintf("\nLoading player ALLOW list from: \"%s\"\n", filename);

            // v2.75 had room for 200 and read 50.  Whoever came after them in a list of
            // those who may come in was turned away, and nothing said why.
            n = num_names;
            while (num_names < MAX_BANS) {
                OSP_clearEntry(num_names);

                res = read_player_entry(f, pl_names[num_names], pl_pass[num_names],
                                        pl_addr[num_names]);
                if (res == -1)
                    break;

                if (!res)
                    continue;

                OSP_plainAddress(addr, pl_addr[num_names], sizeof(addr));
                Q_strlcpy(pl_addr[num_names], addr, sizeof(pl_addr[num_names]));

                if (pl_names[num_names][0]) {
                    gi.dprintf("%s", pl_names[num_names]);
                    if (pl_pass[num_names][0] && strcmp(pl_pass[num_names], "none"))
                        gi.dprintf(", (Pswd: %s)", pl_pass[num_names]);
                    if (pl_addr[num_names][0])
                        gi.dprintf(", (Addr: %s)", pl_addr[num_names]);
                    gi.dprintf("\n");
                } else if (pl_addr[num_names][0])
                    gi.dprintf("Address: %s\n", pl_addr[num_names]);

                num_names++;
            }
            if (num_names == MAX_BANS)
                gi.dprintf("WARNING: no room for more than %d names/addresses.\n", MAX_BANS);
            else
                OSP_clearEntry(num_names);

            fclose(f);
            gi.dprintf("%d names/addresses found.\n\n", num_names - n);
        } else
            gi.dprintf("\n\"%s\" player list not found, no players loaded.\n\n", pathbuf);
    }
}

// -1 = end of file, 0 = comment or blank, 1 = name only, 2 = name + password +
// address. The documented line format is `<name> <tab> <password> <tab>
// <address>` and a comment is a line containing sixteen '#'.
// gamex86.dll: 10035529..100356F8
// gamei386.so: 0006CD08..0006CE44
int read_player_entry(FILE *f, char *name, char *pass, char *addr)
{
    char    line[1024];
    char    *scanp;
    char    *s;
    // FOUR pointers past the buffer: one aliasing `line` for the two strncpys
    // and the first strchr, and a second post-tab pointer for the address field.
    char    *token;                     // invented name
    char    *u;                     // invented name

    if (!fgets(line, 1024, f))
        return -1;

    if ((scanp = strchr(line, '\r')) != NULL)
        * scanp = 0;
    if ((scanp = strchr(line, '\n')) != NULL)
        * scanp = 0;

    if (!strlen(line))
        return 0;

    token = line;
    Q_strlcpy(name, token, 16);
    if (strstr(line, "################"))
        return 0;

    if ((scanp = strchr(token, '\t')) == NULL)
        return 1;
    *scanp = 0;
    scanp++;
    s = scanp;

    Q_strlcpy(name, token, 16);
    Q_strlcpy(pass, s, 32);

    if ((scanp = strchr(s, '\t')) == NULL)
        return 1;
    *scanp = 0;
    scanp++;
    u = scanp;

    Q_strlcpy(pass, s, 32);
    Q_strlcpy(addr, u, MAX_ADDRESS);
    return 2;
}

// An entry is a whole address or a leading part of one, but a partial match
// has to stop on a dot: v2.75 used a plain prefix test, so banning "1.2.3.4"
// also banned 1.2.3.40 through 1.2.3.49.
bool OSP_addrMatch(const char *addr, const char *entry)
{
    size_t  len = strlen(entry);

    if (!len || Q_strncasecmp(addr, entry, len))
        return false;

    return addr[len] == 0 || addr[len] == '.' || addr[len] == ':' ||
           entry[len - 1] == '.' || entry[len - 1] == ':';
}

// 0 = no entry matched, 1 = name matched with no password/address constraint,
// 2 = name matched but the password/address did not, 3 = an address-only entry
// matched, -1 = that name is already on the server. Which of those admits the
// player is player_ban's business, not this function's.
// gamex86.dll: 100356F8..100359A1
// gamei386.so: 0006CE44..0006D122
//
// `ip` is where they have connected from, as the server says.  v2.75 asked the userinfo
// for it, also when somebody changed their name, and by then it is what the client says:
// with "ip" set to the right address they got a name that was reserved for that address.
int OSP_playerAllow(const char *name, char *userinfo, const char *ip)
{
    int     i;
    bool    wanted;     // the file has those who may come in, and not those who may not
    char    plname[16];
    char    addr[MAX_ADDRESS];
    char    *value;
    edict_t *ent;
    int     retval;

    wanted = (int)gi.cvar("player_ban", "0", 0)->value != 0;
    Q_strlcpy(plname, name, sizeof(plname));
    OSP_plainAddress(addr, ip, sizeof(addr));

    if (wanted) {
        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;
            if (!ent->inuse || !ent->client || !ent->client->pers.connected)
                continue;
            if (!strncmp(plname, ent->client->pers.netname, 15))
                return -1;
        }
    }

    // whom a referee has banned stays out, whatever the file says
    for (i = 0; i < num_names; i++) {
        if (!pl_banned[i])
            continue;
        if (pl_names[i][0] && !Q_stricmp(plname, pl_names[i]))
            return 1;
        if (pl_addr[i][0] && OSP_addrMatch(addr, pl_addr[i]))
            return 3;
    }

    retval = wanted;

    for (i = 0; i < num_names; i++) {
        if (pl_banned[i])
            continue;
        if (pl_names[i][0] && !Q_stricmp(plname, pl_names[i])) {
            if (!pl_pass[i][0] && !pl_addr[i][0])
                return !wanted;

            value = Info_ValueForKey(userinfo, "password");
            if (pl_pass[i][0] && strcmp("none", pl_pass[i])) {
                if (!strcmp(value, pl_pass[i]))
                    return 0;
            }

            if (pl_addr[i][0] && OSP_addrMatch(addr, pl_addr[i]))
                return 0;

            retval = 2;
        } else if (!pl_names[i][0]) {
            if (!pl_pass[i][0] && pl_addr[i][0] &&
                OSP_addrMatch(addr, pl_addr[i]))
                return wanted ? 0 : 3;
        }
    }

    return retval;
}

// A place for a ban, or -1.
static int OSP_newBan(void)
{
    int         i;

    for (i = 0; i < num_names; i++)
        if (!pl_names[i][0] && !pl_addr[i][0])
            break;
    if (i == MAX_BANS)
        return -1;
    if (i == num_names)
        num_names++;
    OSP_clearEntry(i);
    pl_banned[i] = true;
    return i;
}

// Either half may be NULL. 0 = both are in the list already, -1 = the table is full,
// -2 = the name went in but the address did not.
// gamex86.dll: 100359A1..10035C2F
// gamei386.so: 0006D124..0006D376
int OSP_addBan(const char *name, const char *addr)
{
    int         i;
    bool        added;

    added = false;

    // An empty one is none.  v2.75 took `r_banaddr ""` for the beginning of every address,
    // and threw everybody off the server, with the referee.
    if (name && name[0]) {
        for (i = 0; i < num_names; i++)
            // A name that is kept for somebody, with a password or an address, is no ban.
            if (OSP_isBan(i) && !Q_stricmp(pl_names[i], name) &&
                !pl_pass[i][0] && !pl_addr[i][0])
                break;
        if (i == num_names) {
            i = OSP_newBan();
            if (i == -1)
                return -1;
            Q_strlcpy(pl_names[i], name, sizeof(pl_names[i]));
            added = true;
        }
    }

    if (addr && addr[0]) {
        for (i = 0; i < num_names; i++)
            if (OSP_isBan(i) && !pl_names[i][0] && !Q_stricmp(pl_addr[i], addr))
                break;
        if (i == num_names) {
            i = OSP_newBan();
            if (i == -1)
                return added ? -2 : -1;
            Q_strlcpy(pl_addr[i], addr, sizeof(pl_addr[i]));
            if (name)
                Q_strlcpy(pl_bname[i], name, sizeof(pl_bname[i]));
            added = true;
        }
    }

    return added;
}

// gamex86.dll: 10035C2F..10035DBD
// gamei386.so: 0006D378..0006D4EE
bool OSP_removeBan(const char *name, const char *addr)
{
    int         i;
    bool        removed;

    removed = false;

    for (i = 0; i < num_names; i++) {
        if (!OSP_isBan(i))
            continue;
        // v2.75 took an empty address for that of every ban that has only a name
        if ((name && name[0] &&
             (!Q_stricmp(pl_names[i], name) || !Q_stricmp(pl_bname[i], name))) ||
            (addr && addr[0] && !pl_names[i][0] && !Q_stricmp(pl_addr[i], addr))) {
            OSP_clearEntry(i);
            removed = true;
        }
    }

    // trim the empty tail back off
    while (num_names && !pl_names[num_names - 1][0] && !pl_addr[num_names - 1][0])
        num_names--;

    return removed;
}

// gamex86.dll: 10035DBD..10035FF0
// gamei386.so: 0006D4F0..0006D688
void OSP_listbans(edict_t *ent)
{
    char    text[128];
    int     i;
    int     count;

    count = 0;
    for (i = 0; i < num_names; i++) {
        if (pl_names[i][0]) {
            Q_snprintf(text, sizeof(text), "Player: %s", pl_names[i]);
            // A referee has no business with the password itself, which belongs to
            // a player.  v2.75 showed it.
            if (pl_pass[i][0] && strcmp(pl_pass[i], "none"))
                Q_strlcat(text, ", [password]", sizeof(text));
            if (pl_addr[i][0]) {
                Q_strlcat(text, ", [", sizeof(text));
                Q_strlcat(text, pl_addr[i], sizeof(text));
                Q_strlcat(text, "]", sizeof(text));
            }
        } else if (pl_addr[i][0]) {
            Q_snprintf(text, sizeof(text), "Address: %s", pl_addr[i]);
            if (pl_bname[i][0]) {
                Q_strlcat(text, ", [", sizeof(text));
                Q_strlcat(text, pl_bname[i], sizeof(text));
                Q_strlcat(text, "]", sizeof(text));
            }
        } else
            continue;

        if (OSP_isBan(i))
            count++;
        else
            Q_strlcat(text, " (may come in)", sizeof(text));
        gi.cprintf(ent, PRINT_HIGH, "%s\n", text);
    }

    gi.cprintf(ent, PRINT_HIGH, "\n%d total ban entries.\n", count);
}

// ==========================================================================
// maps.txt -- the map queue
// ==========================================================================
