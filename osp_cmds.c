// osp_cmds.c -- <INVENTED FILENAME>. The mod's client commands, the vote
// system and the referee commands.
//
// Three groups that share the vote state: the plain `OSP_*_cmd` client
// commands, the `OSP_*_vote` handlers the vote system dispatches through
// `vote_item`, and the `OSP_r*_cmd` referee commands, which are the same
// operations with an admin log line attached.

#include "g_local.h"
#include "bl_main.h"
#include "bl_botcfg.h"
#include "bl_redirgi.h"
#include "bl_spawn.h"

// The pause command's own state.  Defined HERE, not in osp_main.c: real's ELF
// has it in the .data word after osp_display.c's motd_read, and real's DLL puts
// it ahead of every osp_main.c datum -- osp_cmds is the one object between the
// two that both link orders allow.
int who_paused = -1;

void ClientDisconnect(edict_t *ent);

// gamex86.dll: 1001D6F0..1001D70E
// gamei386.so: 0005574C..00055779
void OSP_id_cmd(edict_t *ent)
{
    ent->client->ps.stats[STAT_CHASE] = OSP_changeID(ent);
}

// gamex86.dll: 1001D70E..1001D725
// gamei386.so: 0005577C..000557A5
void OSP_motd_cmd(edict_t *ent)
{
    ent->client->resp.osp_r0ac = level.framenum;
}

// "talkto <player> <message>" -- a private message, with vanilla Cmd_Say_f's
// flood protection copied in verbatim apart from the +1 on the lockout
// countdown.  Players and spectators cannot talk to each other.
// gamex86.dll: 1001D725..1001DB45
// gamei386.so: 000557A8..00055BD2
void OSP_talkto_cmd(edict_t *ent)
{
    char        text[2048];
    char        text2[2048];
    char        msg[2048];
    edict_t     *player;
    char        *p;
    int         i;

    if (gi.argc() < 2)
        return;

    player = OSP_findPlayer(gi.argv(1));

    if (!player) {
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not logged on.\n",
                   gi.argv(1));
        return;
    }

    if ((ent->client->resp.entered != ENTERED_ENTERED &&
         player->client->resp.entered == ENTERED_ENTERED) ||
        (ent->client->resp.entered == ENTERED_ENTERED &&
         player->client->resp.entered != ENTERED_ENTERED)) {
        gi.cprintf(ent, PRINT_HIGH,
                   "\"talkto\" not available between active players and spectators.\n");
        return;
    }

    if (player == ent) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Talking to ourselves again, are we?\n");
        return;
    }

    Q_snprintf(text, 2048, "[%s]:", ent->client->pers.netname);
    Q_snprintf(text2, 2048, "[%s->%s]:", ent->client->pers.netname,
               player->client->pers.netname);

    msg[0] = 0;
    for (i = 2; i < gi.argc(); i++) {
        Q_strlcat(msg, " ", sizeof(msg));
        Q_strlcat(msg, gi.argv(i), sizeof(msg));
    }

    p = msg;
    if (*p == '"') {
        p++;
        p[strlen(p) - 1] = 0;
    }

    Q_strlcat(text, p, sizeof(text));
    Q_strlcat(text2, p, sizeof(text2));
    text[150] = 0;
    text2[170] = 0;

    if (!match_paused && FloodProtect(ent))
        return;

    OSP_Stats_Chat(text);
    Q_strlcat(text, "\n", sizeof(text));
    Q_strlcat(text2, "\n", sizeof(text2));

    if (dedicated->value)
        gi.dprintf("%s", text);

    gi.cprintf(player, PRINT_CHAT, "%s", text);
    gi.cprintf(ent, PRINT_CHAT, "%s", text2);
}

// gamex86.dll: 1001DB45..1001DE3A
// gamei386.so: 00055BD4..00055E89
void OSP_ready_cmd(edict_t *ent, int quiet)
{
    int     t;
    int     x;
    edict_t *cli;

    if (ent->client->resp.osp_r010 > osp_frames)
        return;
    ent->client->resp.osp_r010 = osp_frames + 2;

    if (sync_stat >= 4) {
        gi.cprintf(ent, PRINT_HIGH, "Match has already started.\n");
        return;
    }

    if (ent->client->resp.entered != ENTERED_ENTERED) {
        gi.cprintf(ent, PRINT_HIGH,
                   "You must enter the game to be ready!\n");
        return;
    }

    if (!ent->client->resp.osp_r20c) {
        ent->client->resp.osp_r20c = 1;

        if (OSP_CheckReady() == 2)
            return;

        // Everybody left is a bot: start without waiting them out.
        if (sync_stat < 4 && botglobals.numbots >= OSP_countReady() &&
            !(int)bots_warmuptime->value) {
            OSP_allready_svcmd();
            return;
        }

        if (!quiet)
            gi.bprintf(PRINT_HIGH, "%s is ready!\n",
                       ent->client->pers.greenname);

        if (m_mode < 2 && !(ent->flags & FL_OSP_NOCMD))
            OSP_clientConfigString(ent, CS_OSP_STATUS_DM, "* WARMUP");
        else if (!(ent->flags & FL_OSP_NOCMD) && quiet < 2) {
            for (t = 1; t <= game.maxclients; t++) {
                cli = g_edicts + t;

                if (!cli->inuse || !cli->client ||
                    (cli->flags & FL_OSP_NOCMD))
                    continue;

                for (x = 0; x < 2; x++) {
                    if (OSP_teamCount(x) &&
                        OSP_teamReady(x) == OSP_teamCount(x))
                        OSP_clientConfigString(cli, CS_OSP_SCORE(x),
                                               "     * WARMUP");
                    else if (cli->client->resp.osp_r20c &&
                             x == cli->client->resp.team)
                        OSP_clientConfigString(cli, CS_OSP_SCORE(x),
                                               "     + WARMUP");
                    else if (OSP_teamReady(x))
                        OSP_clientConfigString(cli, CS_OSP_SCORE(x),
                                               "     - WARMUP");
                    else
                        OSP_clientConfigString(cli, CS_OSP_SCORE(x),
                                               "       WARMUP");
                }
            }
        }
    } else if (!(ent->flags & FL_OSP_NOCMD))
        gi.cprintf(ent, PRINT_HIGH, "You are already ready!\n");

    gi.cvar_set("time_remaining", "WARMUP");
}

// "notready".  Drops the caller's ready flag and, if that takes the unready
// count back above the threshold, rewinds the whole match to warmup: every
// client's warmup configstrings are rebuilt, the countdown cells are cleared
// and any demo that had already started is stopped.
// gamex86.dll: 1001DE3A..1001E1E4
// gamei386.so: 00055E8C..000561FB
void OSP_notready_cmd(edict_t *ent, int quiet)
{
    int     notready = 0;
    int     i;
    int     j;
    edict_t *cli;
    bool    limited = ent->client->resp.osp_r010 > osp_frames;

    if (limited && !quiet)
        return;
    ent->client->resp.osp_r010 = osp_frames + 2;

    if (ent->client->resp.entered != ENTERED_ENTERED)
        return;
    if (sync_stat >= 4)
        return;

    ent->client->resp.osp_r20c = 0;

    for (i = 1; i <= game.maxclients; i++) {
        cli = g_edicts + i;

        if (!cli->inuse || !cli->client ||
            cli->client->resp.entered != ENTERED_ENTERED)
            continue;

        if (!cli->client->resp.osp_r20c)
            notready++;
    }

    if (notready <= active_clients *
        (100 - (int)match_readypercent->value) / 100)
        return;

    // Somebody who leaves is not ready, whatever they typed just before.  But everybody is
    // told of it below, and that no faster than one may type, unless it ends a countdown:
    // going in and out could throw the others off the server otherwise.
    if (limited && !sync_stat)
        return;

    if (ent->client->resp.enterframe < level.framenum) {
        if (!quiet)
            gi.bprintf(PRINT_HIGH, "%s is NOT ready!\n",
                       ent->client->pers.greenname);

        sync_frame = level.framenum - 1;
    }

    if (sync_stat)
        gi.bprintf(PRINT_HIGH, "Match moved back to NOT READY status!\n");

    sync_stat = 0;
    gi.cvar_set("time_remaining", "WARMUP");

    for (i = 1; i <= game.maxclients; i++) {
        cli = g_edicts + i;

        if (!cli->inuse || !cli->client || (cli == ent && !quiet) ||
            (cli->flags & FL_OSP_BOT))
            continue;

        if (m_mode < 2) {
            if (cli->client->resp.osp_r20c)
                OSP_clientConfigString(cli, CS_OSP_STATUS_DM, "* WARMUP");
            else
                OSP_clientConfigString(cli, CS_OSP_STATUS_DM, "  WARMUP");

            cli->client->ps.stats[20] = 0;
        } else if (quiet < 2) {
            for (j = 0; j < 2; j++) {
                if (OSP_teamCount(j) &&
                    OSP_teamReady(j) == OSP_teamCount(j))
                    OSP_clientConfigString(cli, CS_OSP_SCORE(j), "     * WARMUP");
                else if (cli->client->resp.osp_r20c &&
                         j == cli->client->resp.team)
                    OSP_clientConfigString(cli, CS_OSP_SCORE(j), "     + WARMUP");
                else if (OSP_teamReady(j) > 0)
                    OSP_clientConfigString(cli, CS_OSP_SCORE(j), "     - WARMUP");
                else
                    OSP_clientConfigString(cli, CS_OSP_SCORE(j), "       WARMUP");
            }
        }

        cli->client->ps.stats[17] = 0;

        if (cli->client->resp.osp_r234) {
            gi.WriteByte(svc_stufftext);
            gi.WriteString("stop\n");
            gi.unicast(cli, true);
        }
    }
}

// gamex86.dll: 1001E1E4..1001E2BD
// gamei386.so: 000561FC..000562AD
void OSP_highscores_cmd(edict_t *ent)
{
    ent->client->showinventory = false;
    ent->client->showhelp = false;

    // resp.osp_r24c is the scoreboard MODE, not a flag: 0 here, 1 from
    // OSP_oldscores_cmd, 2 from OSP_changeObserve/OSP_changeChase and 4 from
    // OSP_showinfo_cmd.
    if ((!ent->client->resp.osp_r24c || ent->client->resp.osp_r24c == 1) &&
        ent->client->showscores) {
        ent->client->showscores = false;
        ent->client->update_chase = 1;
        return;
    }

    ent->client->resp.osp_r24c = 0;
    ent->client->showscores = true;
    ent->client->resp.osp_r244 = 0;
    ent->client->resp.osp_r034 = 0;
    DeathmatchScoreboardMessage(ent, ent->enemy);
    gi.unicast(ent, false);
}

// gamex86.dll: 1001E2BD..1001E35A
// gamei386.so: 000562B0..0005633B
void OSP_showinfo_cmd(edict_t *ent)
{
    if (ent->client->resp.osp_r010 > osp_frames ||
        (ent->flags & FL_OSP_NOCMD))
        return;
    ent->client->resp.osp_r010 = osp_frames + 2;

    if (m_mode) {
        ent->client->resp.osp_r24c = 4;
        ent->client->showscores = true;
        ent->client->resp.osp_r0ac = level.framenum;
        DeathmatchScoreboardMessage(ent, ent);
        gi.unicast(ent, true);
    }
}

// gamex86.dll: 1001E35A..1001E43A
// gamei386.so: 0005633C..0005640B
void OSP_accuracy_cmd(edict_t *ent)
{
    edict_t     *other;

    if (ent->client->resp.osp_r010 > osp_frames ||
        (ent->flags & FL_OSP_NOCMD))
        return;
    ent->client->resp.osp_r010 = osp_frames + 2;

    if (gi.argc() == 1)
        OSP_accuracyInfo(ent, ent->client->pers.netname,
                         ent->client->resp.clientid);
    else {
        other = OSP_findPlayer(gi.argv(1));
        if (!other)
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not logged on.\n",
                       gi.argv(1));
        else
            OSP_accuracyInfo(ent, other->client->pers.netname,
                             other->client->resp.clientid);
    }
}

// gamex86.dll: 1001E43A..1001E60A
// gamei386.so: 0005640C..000565C9
void OSP_accuracyInfo(edict_t *ent, char *name, int cid)
{
    unsigned int    k;
    int         playerno;   /* invented: local copy of the client id */
    int         any;
    int         nindex;

    playerno = cid;
    any = 0;
    if (playerno < 0 || playerno >= q_countof(p_acc) ||
        Q_stricmp(name, p_acc[playerno].netname)) {
        gi.cprintf(ent, PRINT_HIGH, "No accuracy information for \"%s\"\n", name);
        return;
    }

    gi.cprintf(ent, PRINT_HIGH, "\nAccuracy info for \"%s\"\n", name);
    gi.cprintf(ent, PRINT_HIGH, "----------------------------------\n");

    for (k = 0; k < 10; k++) {
        nindex = a_info[k].index;
        if (p_acc[playerno].shots[nindex]) {
            gi.cprintf(ent, PRINT_HIGH, "%s %.1f%% (%d/%d hits)\n",
                       a_info[k].name,
                       (float)(p_acc[playerno].hits[nindex] * 100) /
                       p_acc[playerno].shots[nindex],
                       p_acc[playerno].hits[nindex],
                       p_acc[playerno].shots[nindex]);
            any = 1;
        }
    }

    if (!any)
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" didn't shoot a thing!\n", name);
    else {
        gi.cprintf(ent, PRINT_HIGH, "Total damage given: %d\n",
                   p_acc[playerno].dgiven);
        gi.cprintf(ent, PRINT_HIGH, "Total damage rcvd : %d\n",
                   p_acc[playerno].dtaken);
    }
    gi.cprintf(ent, PRINT_HIGH, "\n");
}

// gamex86.dll: 1001E60A..1001E807
// gamei386.so: 000565CC..00056795
void OSP_oldaccuracy_cmd(edict_t *ent)
{
    int         i;
    int         x;
    int         any;

    x = 0;
    if (ent->client->resp.osp_r010 > osp_frames)
        return;
    ent->client->resp.osp_r010 = osp_frames + 2;

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Players from previous match:\n");
        gi.cprintf(ent, PRINT_HIGH, "----------------------------\n");
        any = 0;
        for (i = 0; i < 256; i++) {
            if (o_acc[i].netname[0]) {
                if (!x) {
                    gi.cprintf(ent, PRINT_HIGH, "%s", o_acc[i].netname);
                    x++;
                } else if (x < 4) {
                    gi.cprintf(ent, PRINT_HIGH, ", %s", o_acc[i].netname);
                    x++;
                } else {
                    gi.cprintf(ent, PRINT_HIGH, "\n%s", o_acc[i].netname);
                    x = 1;
                }
                any = 1;
            }
        }

        if (any)
            gi.cprintf(ent, PRINT_HIGH, "\n\n");
        else
            gi.cprintf(ent, PRINT_HIGH,
                       "No info on players from previous match!\n\n");
        return;
    }

    for (i = 0; i < 256; i++) {
        if (!Q_stricmp(gi.argv(1), o_acc[i].netname)) {
            OSP_oldAccuracyInfo(ent, i);
            return;
        }
    }

    gi.cprintf(ent, PRINT_HIGH, "No accuracy information for \"%s\".\n",
               gi.argv(1));
}

// The o_acc twin of OSP_accuracyInfo: the same page, but read out of the
// previous match's saved accuracy table rather than the live one.
// gamex86.dll: 1001E807..1001E9AB
// gamei386.so: 00056798..00056939
void OSP_oldAccuracyInfo(edict_t *ent, int cid)
{
    unsigned int    k;
    int     nindex;                 // invented name
    int     nfound;

    nfound = 0;

    gi.cprintf(ent, PRINT_HIGH, "\nOld accuracy info for \"%s\"\n",
               o_acc[cid].netname);
    gi.cprintf(ent, PRINT_HIGH,
               "--------------------------------------\n");

    for (k = 0; k < 10; k++) {
        nindex = a_info[k].index;
        if (o_acc[cid].shots[nindex]) {
            gi.cprintf(ent, PRINT_HIGH, "%s %.1f%% (%d/%d hits)\n",
                       a_info[k].name,
                       (double)(100 * o_acc[cid].hits[nindex]) /
                       o_acc[cid].shots[nindex],
                       o_acc[cid].hits[nindex],
                       o_acc[cid].shots[nindex]);
            nfound = 1;
        }
    }

    if (!nfound)
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" didn't shoot a thing!\n",
                   o_acc[cid].netname);
    else {
        gi.cprintf(ent, PRINT_HIGH, "Total damage given: %d\n",
                   o_acc[cid].dgiven);
        gi.cprintf(ent, PRINT_HIGH, "Total damage rcvd : %d\n",
                   o_acc[cid].dtaken);
    }

    gi.cprintf(ent, PRINT_HIGH, "\n");
}

// Somebody who connected as a referee never plays; they have to reconnect with
// ref_status 0 for that.  Returns true, and says so, if they want to all the same.
bool OSP_refuseReferee(edict_t *ent)
{
    if (ent->osp_e39c != 1)
        return false;

    gi.cprintf(ent, PRINT_HIGH, "Sorry, referees cannot enter the game!\n");
    return true;
}

// With match_latejoin 0 or 1 nobody enters a match that has begun.  Returns true,
// and says so, to somebody who is watching and wants to.  Whoever has played in
// this match may come back to it, a captain may invite others, and bots come and go
// as the server likes.
bool OSP_isLatecomer(edict_t *ent)
{
    return sync_stat == 4 && (int)match_latejoin->value <= 1 &&
           ent->client->resp.entered != ENTERED_ENTERED &&
           ent->client->resp.osp_left_framenum < sync_frame &&
           !ent->client->resp.osp_r078 && !(ent->flags & FL_OSP_NOCMD);
}

bool OSP_refuseLatecomer(edict_t *ent)
{
    if (!OSP_isLatecomer(ent))
        return false;

    gi.cprintf(ent, PRINT_HIGH,
               "Sorry, you cannot enter a match in progress\n");
    return true;
}

// gamex86.dll: 1001E9AB..1001EB3F
// gamei386.so: 0005693C..00056A99
void OSP_ffajoin_cmd(edict_t *ent)
{
    if (OSP_refuseReferee(ent))
        return;

    if (OSP_refuseLatecomer(ent))
        return;

    if (ent->client->resp.entered == ENTERED_ENTERED)
        return;

    ent->client->chase_target = NULL;
    ent->client->resp.entered = ENTERED_ENTERED;
    ent->client->resp.osp_r240 = 0;
    ent->client->osp_t040 = 0;
    ent->client->osp_t03c = NULL;

    if (!ent->client->resp.osp_r030) {
        ent->client->resp.osp_r030 = 1;
        ent->client->resp.enterframe = level.framenum;
        OSP_setSingleAccuracy(ent);
    } else
        ent->client->resp.enterframe = level.framenum - ent->client->resp.osp_r2d4;

    active_clients++;
    gi.bprintf(PRINT_HIGH, "%s entered the game (clients = %i)\n",
               ent->client->pers.netname, active_clients);
    ent->client->resp.score = ent->client->resp.osp_r248;
    ent->client->resp.osp_r0a0--;
    ent->client->resp.osp_r09c--;
    EntityListAdd(ent);
    OSP_DoRankSort();
    OSP_Stats_PlayerEnter(ent);
}

// Counts who is there, for everything that asks for a share of them.
static void OSP_countClients(void)
{
    edict_t     *e;
    int         i;
    int         bots;

    connected_clients = 0;
    active_clients = 0;
    bots = 0;

    for (i = 1; i <= game.maxclients; i++) {
        e = g_edicts + i;
        if (e->inuse && e->client && e->client->pers.connected) {
            connected_clients++;
            if (e->client->resp.entered == ENTERED_ENTERED)
                active_clients++;
            if (e->flags & FL_OSP_BOT)
                bots++;
        }
    }

    botglobals.numbots = bots;
    OSP_countVotedBots();
}

// Whether somebody has a say in a vote.  Whoever plays has one, and bots never do.
// Those who watch have one if nobody plays, and with vote_countspectators also until a
// match begins.  A referee who watches may vote too, see OSP_castVote, but that is no
// matter of numbers.
bool OSP_hasSay(const edict_t *ent)
{
    if (!ent->inuse || !ent->client || !ent->client->pers.connected ||
        (ent->flags & FL_OSP_BOT))
        return false;
    if (ent->client->resp.entered == ENTERED_ENTERED)
        return true;
    if ((int)vote_countspectators->value && sync_stat != 4)
        return true;
    return active_clients - botglobals.numbots <= 0;
}

// The count: the votes of those who are there and have a say, and how many have one.
//
// v2.75 kept two numbers that only went up.  The vote of somebody who left stayed in
// them, and when they connected again they could vote once more.  And whoever watched a
// match could vote, with vote_countspectators, but was not among those that the
// percentage is of.
static int OSP_countVotes(void)
{
    edict_t     *e;
    int         i;
    int         voters;

    OSP_countClients();

    vote_yea = 0;
    vote_nay = 0;
    voters = 0;

    for (i = 1; i <= game.maxclients; i++) {
        e = g_edicts + i;
        if (!OSP_hasSay(e))
            continue;
        voters++;
        if (e->client->resp.osp_r2d8 == VOTED_YES)
            vote_yea++;
        else if (e->client->resp.osp_r2d8 == VOTED_NO)
            vote_nay++;
    }

    // Nobody may be left, and everything below divides by this.
    if (voters < 1)
        voters = 1;

    // a referee's vote carries the room
    if (vote_referee) {
        vote_yea = vote_referee == VOTED_YES ? voters : 0;
        vote_nay = voters - vote_yea;
    }
    return voters;
}

// "vote <what> <value>".  Two calling conventions: with mode 0 the command
// reads its own arguments (and is rate-limited through resp.osp_r010); with
// mode non-zero the caller supplies argc/what/value directly, which is how the
// voting menus propose without going through the console.
// Every arm either sets vote_item and falls through to the propose tail, or
// leaves it at zero, which the `if (!vote_item)` there turns into a no-op --
// so a rejected vote needs no early return of its own.
// gamex86.dll: 1001EB3F..1001FBBE
// gamei386.so: 00056A9C..00057CB1
void OSP_vote_cmd(edict_t *ent, int mode, int nargs, char *what, char *value)
{
    char    *arg1;
    char    *arg2;
    char    number[16];
    cvar_t  *bfg_cv;
    cvar_t  *quad_cv;
    bot_t   *bp;
    edict_t *kick;
    int     nc;
    int     nbots;
    int     n;          // what arg2 is as a number
    int     room;       // for bots

    bfg_cv = gi.cvar("allow_bfg", "1", 0);
    quad_cv = gi.cvar("allow_item_quad", "1", 0);

    OSP_countClients();

    if (!connected_clients)
        return;

    if (!mode) {
        if (ent->client->resp.osp_r010 > osp_frames)
            return;
        ent->client->resp.osp_r010 = osp_frames + 2;

        nc = gi.argc();
        arg1 = gi.argv(1);
        arg2 = gi.argv(2);
    } else {
        nc = nargs;
        arg1 = what;
        arg2 = value;
    }
    n = nc > 2 ? Q_atoi(arg2) : 0;
    room = min(game.maxclients - connected_clients - BotsQueued(),
               (int)vote_bots_max->value - bots_votedin);

    if (!(int)vote_enable->value) {
        gi.cprintf(ent, PRINT_HIGH, "Voting disabled on this server.\n");
        return;
    }

    if (!OSP_hasSay(ent) && !ent->osp_e39c) {
        gi.cprintf(ent, PRINT_HIGH, "Observers cannot vote with active\n");
        gi.cprintf(ent, PRINT_HIGH, "players in the game.\n");
        return;
    }

    if (match_paused) {
        gi.cprintf(ent, PRINT_HIGH, "Cannot vote during a paused match.\n");
        return;
    }

    if (nc == 1) {
        if (!vote_inprogress) {
            gi.cprintf(ent, PRINT_HIGH, "\"vote\" Commands:\n\n");
            gi.cprintf(ent, PRINT_HIGH, " vote map <mapname>     New map\n");
            gi.cprintf(ent, PRINT_HIGH, " vote config \"name\"     New server config\n");
            gi.cprintf(ent, PRINT_HIGH, " vote timelimit <min>   New timelimit\n");
            gi.cprintf(ent, PRINT_HIGH, " vote fraglimit <frags> New fraglimit\n");
            gi.cprintf(ent, PRINT_HIGH, " vote hook <1|0>        Enable/disable hook\n");
            gi.cprintf(ent, PRINT_HIGH, " vote runes <1|0>       Enable/disable runes\n");
            gi.cprintf(ent, PRINT_HIGH, " vote quad <1|0>        Enable/disable quad\n");
            gi.cprintf(ent, PRINT_HIGH, " vote bfg  <1|0>        Enable/disable BFG\n");
            gi.cprintf(ent, PRINT_HIGH, " vote kick <name/ID>    Kick player\n");
            gi.cprintf(ent, PRINT_HIGH, " vote toggles <value>   Specify item toggle flags\n");
            gi.cprintf(ent, PRINT_HIGH, " vote addbot <#>        Add <#> bots\n");
            gi.cprintf(ent, PRINT_HIGH, " vote rembot <#>        Remove <#> bots\n");
            gi.cprintf(ent, PRINT_HIGH, " vote yes               Accept current vote\n");
            gi.cprintf(ent, PRINT_HIGH, " vote no                Deny current vote\n");
            gi.cprintf(ent, PRINT_HIGH, " vote                   Help or show current vote\n");
            gi.cprintf(ent, PRINT_HIGH, "(More info in the voting sections of the menu)\n\n");
            return;
        }

        OSP_voteinfo(ent, 0);
        OSP_votePercent(ent);
        return;
    }

    if (!Q_stricmp(arg1, "yes")) {
        OSP_yes_cmd(ent);
        return;
    }

    if (!Q_stricmp(arg1, "no")) {
        OSP_no_cmd(ent);
        return;
    }

    if (vote_inprogress) {
        gi.cprintf(ent, PRINT_HIGH, "\nVote already in progress:\n");
        OSP_voteinfo(ent, 0);
        OSP_votePercent(ent);
        return;
    }

    if (!Q_stricmp(arg1, "map")) {
        if (!(int)vote_enable_map->value) {
            gi.cprintf(ent, PRINT_HIGH, "Map voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            OSP_mapList(ent);
            gi.cprintf(ent, PRINT_HIGH, "Usage: vote map <mapname>\n\n");
        } else if (OSP_mapExists(ent, arg2, 0))
            vote_item = 1;
    } else if (!Q_stricmp(arg1, "config")) {
        if (!(int)vote_enable_config->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Server config voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            OSP_configList(ent);
            gi.cprintf(ent, PRINT_HIGH,
                       "Usage: vote config \"config_name\"\n\n");
        } else if (OSP_configExists(ent, arg2))
            vote_item = 2;
    } else if (!Q_stricmp(arg1, "timelimit") || !Q_stricmp(arg1, "tl")) {
        if (!(int)vote_enable_time->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "timelimit voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH, "Current timelimit: %d\n",
                       (int)timelimit->value);
        else if (n < 0 || n > (int)menu_maxtime->value)
            gi.cprintf(ent, PRINT_HIGH, "Invalid timelimit!\n");
        else
            vote_item = 4;
    } else if (!Q_stricmp(arg1, "fraglimit") || !Q_stricmp(arg1, "fl")) {
        if (!(int)vote_enable_frag->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "fraglimit voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH, "Current fraglimit: %d\n",
                       (int)fraglimit->value);
        else if (n < 0 || n > (int)menu_maxfrag->value)
            gi.cprintf(ent, PRINT_HIGH, "Invalid fraglimit!\n");
        else
            vote_item = 8;
    } else if (!Q_stricmp(arg1, "hook")) {
        if (!(int)vote_enable_hook->value) {
            gi.cprintf(ent, PRINT_HIGH, "Hook voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            if ((int)hook_enable->value)
                gi.cprintf(ent, PRINT_HIGH, "Hook is currently ENABLED.\n");
            else
                gi.cprintf(ent, PRINT_HIGH, "Hook is currently DISABLED.\n");
        } else {
            n = n != 0;
            vote_item = 0x10;
        }
    } else if (!Q_stricmp(arg1, "runes")) {
        if (!(int)vote_enable_runes->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Runes voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            if (rune_stat)
                gi.cprintf(ent, PRINT_HIGH, "Runes are currently ENABLED.\n");
            else
                gi.cprintf(ent, PRINT_HIGH, "Runes are currently DISABLED.\n");
        } else {
            n = n != 0;
            vote_item = 0x800;
        }
    } else if (!Q_stricmp(arg1, "toggles")) {
        if (!(int)vote_enable_toggles->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Item toggle voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH, "Current item toggles: %d\n",
                       item_settings);
        else if (n < 0 || n >= 256)
            gi.cprintf(ent, PRINT_HIGH,
                       "Invalid item toggle setting (%d) (%d)!\n",
                       n, item_settings);
        else
            vote_item = 0x20;
    } else if (!Q_stricmp(arg1, "bfg")) {
        if (!(int)vote_enable_toggles->value) {
            gi.cprintf(ent, PRINT_HIGH, "BFG voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            if ((int)bfg_cv->value)
                gi.cprintf(ent, PRINT_HIGH, "BFG is currently ENABLED.\n");
            else
                gi.cprintf(ent, PRINT_HIGH, "BFG is currently DISABLED.\n");
        } else {
            n = n != 0;
            vote_item = 0x40;
        }
    } else if (!Q_stricmp(arg1, "quad")) {
        if (!(int)vote_enable_toggles->value) {
            gi.cprintf(ent, PRINT_HIGH, "Quad voting is currently disabled.\n");
            return;
        }

        if (nc == 2) {
            if ((int)quad_cv->value)
                gi.cprintf(ent, PRINT_HIGH, "Quad is currently ENABLED.\n");
            else
                gi.cprintf(ent, PRINT_HIGH, "Quad is currently DISABLED.\n");
        } else {
            n = n != 0;
            vote_item = 0x80;
        }
    } else if (!Q_stricmp(arg1, "kick") || !Q_stricmp(arg1, "kickplayer")) {
        if (!(int)vote_enable_kick->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Kick Player voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH,
                       "\nUsage: vote kick [player_name or player_ID]\n\n");
        else {
            kick = OSP_findPlayer(arg2);

            if (!kick) {
                gi.cprintf(ent, PRINT_HIGH, "\n*** Could not find \"%s\".\n",
                           arg2);
                gi.cprintf(ent, PRINT_HIGH,
                           "Try quoting the name or use the player's ID.\n\n");
            } else if (kick->osp_e39c) {
                gi.cprintf(ent, PRINT_HIGH,
                           "\n*** Cannot vote to kick referees!\n");
                return;
            } else {
                // The vote carries the ID, not the name.
                n = kick->client->resp.clientid;
                vote_item = 0x1000;
            }
        }
    } else if (!Q_stricmp(arg1, "specbot") || !Q_stricmp(arg1, "specificbot")) {
        CheckForNewBotFile();

        for (nbots = 0, bp = botlist; bp; bp = bp->next, nbots++)
            ;

        if (!(int)vote_enable_bots->value) {
            gi.cprintf(ent, PRINT_HIGH, "Bot voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH,
                       "voted bots in the game: %d (max=%d).\n",
                       bots_votedin, (int)vote_bots_max->value);
        else if (connected_clients >= game.maxclients)
            gi.cprintf(ent, PRINT_HIGH,
                       "Sorry server is full, cannot add anymore bots.\n");
        else if (room < 1)
            gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot add anymore bots.\n");
        else if (n < 0 || n >= nbots)
            gi.cprintf(ent, PRINT_HIGH, "Voted bot # out of range\n");
        else
            vote_item = 0x100;
    } else if (!Q_stricmp(arg1, "addbots") || !Q_stricmp(arg1, "addbot")) {
        if (!(int)vote_enable_bots->value) {
            gi.cprintf(ent, PRINT_HIGH, "Bot voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH,
                       "voted bots in the game: %d (max=%d).\n",
                       bots_votedin, (int)vote_bots_max->value);
        else if (connected_clients >= game.maxclients)
            gi.cprintf(ent, PRINT_HIGH,
                       "Sorry server is full, cannot add anymore bots.\n");
        else if (room < 1)
            gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot add anymore bots.\n");
        else if (n > room)
            // v2.75 asked for less than n + how many there are, and that is a
            // negative number for the largest n: two billion bots
            gi.cprintf(ent, PRINT_HIGH, "You can add in only %d more bots.\n",
                       room);
        else if (n < 1)
            gi.cprintf(ent, PRINT_HIGH, "Cannot add less than 1 bot!\n");
        else
            vote_item = 0x200;
    } else if (!Q_stricmp(arg1, "rembots") || !Q_stricmp(arg1, "removebots") ||
               !Q_stricmp(arg1, "rembot") || !Q_stricmp(arg1, "removebot")) {
        if (!(int)vote_enable_bots->value) {
            gi.cprintf(ent, PRINT_HIGH, "Bot voting is currently disabled.\n");
            return;
        }

        if (nc == 2)
            gi.cprintf(ent, PRINT_HIGH,
                       "voted bots in the game: %d (max=%d).\n",
                       bots_votedin, (int)vote_bots_max->value);
        else if (!botglobals.numbots)
            gi.cprintf(ent, PRINT_HIGH, "Sorry, no more bots to remove!\n");
        else if (n > bots_votedin)
            gi.cprintf(ent, PRINT_HIGH, "You can remove only %d more bots.\n",
                       bots_votedin);
        else if (n < 1)
            gi.cprintf(ent, PRINT_HIGH, "Cannot remove less than 1 bot!\n");
        else
            vote_item = 0x400;
    } else
        gi.cprintf(ent, PRINT_HIGH, "Invalid vote selection \"%s\"\n", arg1);

    if (vote_item) {
        vote_inprogress = 1;
        vote_frametime = level.framenum + (int)vote_time->value * 10;

        // Everything but a map or a configuration is a number, and it is kept as the
        // number that has been checked, and that everybody reads.  v2.75 kept what had
        // been typed: `vote timelimit 1e9` was a vote for one minute, and then the
        // server took it for a billion.
        if (vote_item > 2) {
            Q_snprintf(number, sizeof(number), "%d", n);
            arg2 = number;
        }
        Q_strlcpy(vote_value, arg2 ? arg2 : "", sizeof(vote_value));

        ent->client->resp.osp_r2d8 = VOTED_YES;
        // a referee's vote decides it outright
        if (ent->osp_e39c)
            vote_referee = VOTED_YES;

        gi.bprintf(PRINT_HIGH, "%s has initiated a vote!\n",
                   ent->client->pers.greenname);
        OSP_voteinfo(ent, 1);
        OSP_Stats_Vote("Propose", arg1, arg2);
        OSP_checkVote();
    }
}

// gamex86.dll: 1001FBBE..1001FE09
// gamei386.so: 00057CB4..00057EC7
void OSP_votePercent(edict_t *ent)
{
    int     voters = OSP_countVotes();

    gi.cprintf(ent, PRINT_HIGH, "%d%% have accepted.\n%d%% have declined.\n",
               vote_yea * 100 / voters, vote_nay * 100 / voters);
    gi.cprintf(ent, PRINT_HIGH, " ** Need %d%% to decide vote.\n\n",
               (int)vote_threshold->value);
}

/*
==============
OSP_voteSummary

The same two percentages as one menu line.  v2.75 got here by casting the
menu's text buffer to edict_t * and passing it as `ent`, which left the write
unbounded as well as untyped.
==============
*/
void OSP_voteSummary(char *out, size_t size)
{
    int     voters = OSP_countVotes();

    Q_snprintf(out, size, "%d%% Accepted, %d%% Declined.",
               vote_yea * 100 / voters, vote_nay * 100 / voters);
}

// gamex86.dll: 1001FE09..1001FE9B
// gamei386.so: 00057EC8..00057F7A
void OSP_map_vote(void)
{
    OSP_Stats_Vote("Pass", "map", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: map - %s", vote_value);

    if (OSP_mapExists(NULL, vote_value, true)) {
        sl_SoftGameEnd(&gi, level);
        OSP_Stats_MatchEnd("player map vote");
        manual_map = 1;
        EndDMLevel();
    }
}

// gamex86.dll: 1001FE9B..1001FFA3
// gamei386.so: 00057F7C..000580B7
void OSP_config_vote(void)
{
    char        cmd[256];

    OSP_Stats_Vote("Pass", "config", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: config - %s", vote_value);

    if (OSP_configExists(NULL, vote_value)) {
        sl_SoftGameEnd(&gi, level);
        OSP_Stats_MatchEnd("player config vote");
        manual_map = 2;
        gi.cvar_set("__current_config", vote_value);
        gi.dprintf("Changing to config: %s\n", vote_value);
        // Quoted, for the reason at the other two exec sites: a config name is
        // a filename out of serverconfigs.txt and one containing a space would
        // split into two tokens.  `vote_value` has been normalised to the
        // operator's own spelling by OSP_configExists above.
        Q_snprintf(cmd, sizeof(cmd), "exec \"%s\"\n", vote_value);
        gi.AddCommandString(cmd);
        OSP_loadMaps();
        EndDMLevel();
    }
}

// gamex86.dll: 1001FFA3..10020011
// gamei386.so: 000580B8..0005814B
void OSP_timelimit_vote(void)
{
    gi.bprintf(PRINT_HIGH, "New timelimit: %s\n", vote_value);
    OSP_Stats_Vote("Pass", "timelimit", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: timelimit - %s", vote_value);
    gi.cvar_set("timelimit", vote_value);
    OSP_setShowParams();
    hs_mode = 0;
}

// gamex86.dll: 10020011..1002007F
// gamei386.so: 0005814C..000581DF
void OSP_fraglimit_vote(void)
{
    gi.bprintf(PRINT_HIGH, "New fraglimit: %s\n", vote_value);
    OSP_Stats_Vote("Pass", "fraglimit", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: fraglimit - %s", vote_value);
    gi.cvar_set("fraglimit", vote_value);
    OSP_setShowParams();
    hs_mode = 0;
}

// gamex86.dll: 1002007F..1002012E
// gamei386.so: 000581E0..000582D4
void OSP_hook_vote(void)
{
    gi.cvar_set("hook_enable", vote_value);
    OSP_setShowParams();

    if ((int)hook_enable->value) {
        gi.bprintf(PRINT_HIGH, "Hook is ENABLED.\n");
        OSP_Stats_Vote("Pass", "hook", "enabled");
        if (server_log)
            OSP_logAdminLog("Vote_Pass: hook - enabled");
    } else {
        gi.bprintf(PRINT_HIGH, "Hook is DISABLED.\n");
        OSP_Stats_Vote("Pass", "hook", "disabled");
        if (server_log)
            OSP_logAdminLog("Vote_Pass: hook - disabled");
    }

    OSP_setFeatures();
}

// gamex86.dll: 1002012E..1002020B
// gamei386.so: 000582D4..000583EF
void OSP_runes_vote(void)
{
    OSP_setShowParams();

    if (Q_atoi(vote_value)) {
        rune_stat = RUNE_RESIST | RUNE_STRENGTH | RUNE_HASTE | RUNE_REGEN | RUNE_VAMPIRE;
        gi.bprintf(PRINT_HIGH, "Runes are ENABLED.\n");
        OSP_Stats_Vote("Pass", "runes", "enabled");
        if (server_log)
            OSP_logAdminLog("Vote_Pass: runes - enabled");
        runespawn = 0;
        OSP_setupRuneSpawn(0);
    } else {
        rune_stat = 0;
        gi.bprintf(PRINT_HIGH, "Runes are DISABLED.\n");
        OSP_Stats_Vote("Pass", "runes", "disabled");
        if (server_log)
            OSP_logAdminLog("Vote_Pass: runes - disabled");
        OSP_removeRunes();
    }

    gi.dprintf("rune_stat: %d\n", rune_stat);
    OSP_setFeatures();
}

// gamex86.dll: 1002020B..1002026E
// gamei386.so: 000583F0..0005847C
void OSP_toggle_vote(void)
{
    gi.bprintf(PRINT_HIGH, "New item toggles passed!\n");
    OSP_Stats_Vote("Pass", "item_toggle", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: items - %s", vote_value);
    item_settings = Q_atoi(vote_value);
    OSP_changeItems();
    OSP_setShowParams();
}

// gamex86.dll: 1002026E..1002030E
// gamei386.so: 0005847C..00058539
void OSP_bfg_vote(void)
{
    if (!Q_atoi(vote_value)) {
        gi.bprintf(PRINT_HIGH, "The BFG is now disabled.\n");
        item_settings &= ~ITEM_SET_BFG;
        if (server_log)
            OSP_logAdminLog("Vote_Pass: bfg - disabled");
    } else {
        gi.bprintf(PRINT_HIGH, "The BFG is now enabled.\n");
        item_settings |= ITEM_SET_BFG;
        if (server_log)
            OSP_logAdminLog("Vote_Pass: bfg - enabled");
    }
    OSP_Stats_Vote("Pass", "bfg_status", vote_value);
    OSP_changeItems();
    OSP_setShowParams();
}

// gamex86.dll: 1002030E..100203AE
// gamei386.so: 0005853C..000585F9
void OSP_quad_vote(void)
{
    if (!Q_atoi(vote_value)) {
        gi.bprintf(PRINT_HIGH, "The Quad is now disabled\n");
        item_settings &= ~ITEM_SET_QUAD;
        if (server_log)
            OSP_logAdminLog("Vote_Pass: quad - disabled");
    } else {
        gi.bprintf(PRINT_HIGH, "The Quad is now enabled\n");
        item_settings |= ITEM_SET_QUAD;
        if (server_log)
            OSP_logAdminLog("Vote_Pass: quad - enabled");
    }
    OSP_Stats_Vote("Pass", "quad_status", vote_value);
    OSP_changeItems();
    OSP_setShowParams();
}

// Disconnects a player whom the server does not want.  They did not drop out, so no
// place is kept for them and the game does not wait for them to come back.
void OSP_throwOut(edict_t *ent)
{
    ent->client->resp.osp_r07c[0] = 1;
    OSP_forgetClient(ent);

    gi.WriteByte(svc_disconnect);
    gi.unicast(ent, true);
    ClientDisconnect(ent);
}

// Whether somebody has been thrown out and is still connected, as far as anybody
// knows.  It is up to their client to go.  Q2PRO drops one that does not, but to
// other servers it is a client like any other, so nothing it sends may count.
bool OSP_isOut(edict_t *ent)
{
    return !ent->inuse && ent->client->resp.osp_r07c[0];
}

// Has the server drop whoever did not go in the time ClientDisconnect gave them.
// Counted in frames that also run while a match is paused, and across a map change.
void OSP_dropThrownOut(void)
{
    int     i;

    for (i = 0; i < game.maxclients; i++) {
        client_respawn_t    *resp = &game.clients[i].resp;

        // The server gets round to it a frame later.  Their place stays taken for
        // another second, or a bot could get it first and be dropped with them.
        if (resp->osp_out_frames && --resp->osp_out_frames == BASE_FRAMERATE)
            gi.AddCommandString(va("kick %d\n", i));
    }
}

// Whether somebody has connected and is still loading the level.  They are not in the
// game before ClientBegin, so nothing else says that their place is taken.
bool OSP_isLoading(edict_t *ent)
{
    return !ent->inuse && ent->client->pers.connected &&
           ent->client->resp.osp_load_frames < 10 * 60 * BASE_FRAMERATE;
}

// Not every server says when somebody gives up while they are loading.  Where it does
// not, they count as gone after ten minutes.  Counted like the frames above.
void OSP_countLoading(void)
{
    int     i;
    edict_t *ent;

    if (sv_features && (int)sv_features->value & GMF_WANT_ALL_DISCONNECTS)
        return;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;

        if (ent->inuse || !ent->client->pers.connected)
            ent->client->resp.osp_load_frames = 0;
        else
            ent->client->resp.osp_load_frames++;
    }
}

// Sends away somebody who came after the match had begun, which match_latejoin 0
// does not allow, unless that match is over by now or they are a referee.
void OSP_turnAway(edict_t *ent)
{
    int     mins;
    int     secs;

    ent->client->resp.osp_answer_framenum = 0;
    if (sync_stat != 4 || (int)match_latejoin->value || ent->osp_e39c)
        return;

    mins = (int)(timelimit->value + overtime_timer -
                 (level.framenum - sync_frame) / 600) - 1;
    secs = (int)((overtime_timer + timelimit->value) * 60 -
                 (level.framenum - sync_frame) / 10) - mins * 60 - 1;
    if (secs == 60) {
        secs = 0;
        mins++;
    } else if (mins < 0) {
        secs = 0;
        mins = 0;
    }
    gi.cprintf(ent, PRINT_HIGH,
               "Match already started.\nTime left in match: %d:%.2d\n", mins, secs);
    OSP_throwOut(ent);
}

// Carry out a passed "kick" vote.  A referee cannot be kicked this way -- that
// arm logs a Fail and gives up on the vote entirely rather than moving on to
// the next client.  Bots leave through BotServerCommand, everyone else through
// OSP_throwOut.
// gamex86.dll: 100203AE..10020570
// gamei386.so: 000585FC..000587D8
void OSP_kick_vote(void)
{
    char    scratch[64];
    int     t;
    edict_t *cli;

    for (t = 1; t <= game.maxclients; t++) {
        cli = g_edicts + t;

        if (!cli->inuse || !cli->client ||
            cli->client->resp.clientid != Q_atoi(vote_value))
            continue;

        if (cli->osp_e39c) {
            gi.bprintf(PRINT_HIGH,
                       "** CANNOT KICK REFEREES BY VOTE -- vote ignored.\n");
            Q_snprintf(scratch, sizeof(scratch), "%s [ID: %d] (REFEREE)",
                       cli->client->pers.netname, cli->client->resp.clientid);
            OSP_Stats_Vote("Fail", "kick_player", scratch);

            if (server_log)
                OSP_logAdminLog("Vote_Fail: kick_player - %s", scratch);

            return;
        }

        gi.bprintf(PRINT_HIGH, "%s has been kicked by vote.\n",
                   cli->client->pers.netname);
        Q_snprintf(scratch, sizeof(scratch), "%s [ID: %d]",
                   cli->client->pers.netname, cli->client->resp.clientid);
        OSP_Stats_Vote("Pass", "kick_player", scratch);

        if (server_log)
            OSP_logAdminLog("Vote_Pass: kick_player - %s", scratch);

        if (!(cli->flags & FL_OSP_BOT))
            OSP_throwOut(cli);
        else
            OSP_removeBots(1, cli->client->pers.netname);
    }
}

// gamex86.dll: 10020570..10020673
// gamei386.so: 000587D8..000588BA
void OSP_specbot_vote(void)
{
    int         count;
    bot_t       *bot;
    int         i;

    CheckForNewBotFile();

    for (count = 0, bot = botlist; bot; bot = bot->next, count++)
        ;

    // CheckForNewBotFile() may have shortened the list since the vote was
    // proposed, so walk it defensively rather than trusting the index.
    for (i = 0, bot = botlist; bot && i < Q_atoi(vote_value);
         i++, bot = bot->next)
        ;

    if (!bot) {
        gi.bprintf(PRINT_HIGH, "Voted bot is no longer available.\n");
        return;
    }

    BotServerCommand("sv", "addbot", bot->name, bot->skin, bot->charfile,
                     bot->charname, NULL);
    bots_votedin++;
    gi.bprintf(PRINT_HIGH, "Bot: \"%s\" added!\n", bot->name);
    OSP_setShowParams();
    OSP_Stats_Vote("Pass", "specbot", bot->name);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: specific_bot - %s", bot->name);
}

// No more bots can have been voted in than there are, or are about to come.
//
// v2.75 forgot all of them then.  So one of three could be voted out, and after that the
// other two could not, and the server allowed `vote_bots_max` more.
void OSP_countVotedBots(void)
{
    int         bots = botglobals.numbots + BotsQueued();

    if (bots_votedin > bots)
        bots_votedin = bots;
}

// Takes out bots that somebody wants gone: this one, or as many as that.  So many less have
// been voted in, or the server would get others for them, see CheckMinimumPlayers.
void OSP_removeBots(int count, const char *name)
{
    int         voted = bots_votedin;
    int         before;

    for (; count > 0; count--) {
        before = botglobals.numbots;
        if (name)
            BotServerCommand("sv", "removebot", (char *)name, NULL);
        else
            BotServerCommand("sv", "removebot", NULL);
        if (botglobals.numbots >= before)
            break;
        voted--;
    }

    bots_votedin = max(voted, 0);
}

// gamex86.dll: 10020673..10020736
// gamei386.so: 000588BC..000589AC
void OSP_addbots_vote(void)
{
    int         i;

    for (i = 0; i < Q_atoi(vote_value); i++)
        if (!AddRandomBot(NULL))
            return;     // and everybody has been told why

    bots_votedin += Q_atoi(vote_value);

    if (Q_atoi(vote_value) == 1)
        gi.bprintf(PRINT_HIGH, "1 new bot added!\n");
    else
        gi.bprintf(PRINT_HIGH, "%s new bots added!\n", vote_value);

    OSP_Stats_Vote("Pass", "addbots", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: addbots - %s", vote_value);
    OSP_setShowParams();
}

// gamex86.dll: 10020736..1002081B
// gamei386.so: 000589AC..00058AC4
void OSP_removebots_vote(void)
{
    OSP_Stats_Vote("Pass", "removebots", vote_value);
    if (server_log)
        OSP_logAdminLog("Vote_Pass: removebots - %s", vote_value);

    OSP_clearVotes();
    OSP_removeBots(Q_atoi(vote_value), NULL);

    if (Q_atoi(vote_value) == 1)
        gi.bprintf(PRINT_HIGH, "1 bot removed!\n");
    else
        gi.bprintf(PRINT_HIGH, "%s bots removed!\n", vote_value);

    OSP_setShowParams();
}

// `yes` and `no`.
static void OSP_castVote(edict_t *ent, int vote)
{
    if (!(int)vote_enable->value) {
        gi.cprintf(ent, PRINT_HIGH, "Voting disabled on this server.\n");
        return;
    }

    OSP_countClients();
    if (!OSP_hasSay(ent) && !ent->osp_e39c) {
        gi.cprintf(ent, PRINT_HIGH, "Observers cannot vote with active\n");
        gi.cprintf(ent, PRINT_HIGH, "players in the game.\n");
        return;
    }

    if (!vote_inprogress) {
        gi.cprintf(ent, PRINT_HIGH, "There is no vote currently in progress!\n");
        return;
    }

    if (match_paused) {
        gi.cprintf(ent, PRINT_HIGH, "Cannot vote during a paused match.\n");
        return;
    }

    if (ent->client->resp.osp_r2d8) {
        gi.cprintf(ent, PRINT_HIGH, "You have already voted!\n");
        return;
    }

    ent->client->resp.osp_r2d8 = vote;
    // a referee's vote decides it outright
    if (ent->osp_e39c)
        vote_referee = vote;
    OSP_checkVote();
}

// gamex86.dll: 1002081B..1002095D
// gamei386.so: 00058AC4..00058C2F
void OSP_yes_cmd(edict_t *ent)
{
    OSP_castVote(ent, VOTED_YES);
}

// gamex86.dll: 1002095D..10020A9F
// gamei386.so: 00058C30..00058D9B
void OSP_no_cmd(edict_t *ent)
{
    OSP_castVote(ent, VOTED_NO);
}

// Called with every vote, and when somebody leaves.  Recounts (a vote can outlive the
// players that started it), then either carries the vote out or declares it failed.  It has
// failed as soon as those who have not said "no" are too few for it to pass.
//
// v2.75 divided the "no" votes by the percentage of the "yes" votes instead: 2 of 32 were
// enough to end a vote, and 7 of 10 were not when the other 3 had said "yes".
// gamex86.dll: 10020A9F..10020CFB
// gamei386.so: 00058D9C..000591DB
void OSP_checkVote(void)
{
    int     voters = OSP_countVotes();
    int     nitem;

    if (vote_yea && vote_yea * 100 / voters >= (int)vote_threshold->value) {
        nitem = vote_item;
        OSP_clearVotes();
        gi.bprintf(PRINT_HIGH, "Vote passed!\n");

        if (nitem == 1)
            OSP_map_vote();
        else if (nitem == 2)
            OSP_config_vote();
        else if (nitem == 4)
            OSP_timelimit_vote();
        else if (nitem == 8)
            OSP_fraglimit_vote();
        else if (nitem == 0x10)
            OSP_hook_vote();
        else if (nitem == 0x800)
            OSP_runes_vote();
        else if (nitem == 0x20)
            OSP_toggle_vote();
        else if (nitem == 0x40)
            OSP_bfg_vote();
        else if (nitem == 0x80)
            OSP_quad_vote();
        else if (nitem == 0x1000)
            OSP_kick_vote();
        else if (nitem == 0x100)
            OSP_specbot_vote();
        else if (nitem == 0x200)
            OSP_addbots_vote();
        else if (nitem == 0x400)
            OSP_removebots_vote();
        else
            gi.bprintf(PRINT_HIGH, "Uhh, what were we voting on again?\n");

        OSP_closeMenus();
    } else if (vote_nay && ((voters - vote_nay) * 100 / voters < (int)vote_threshold->value ||
                            vote_nay == voters)) {
        gi.bprintf(PRINT_HIGH, "Vote failed: %d to %d\n", vote_nay, vote_yea);
        OSP_clearVotes();
        OSP_closeMenus();
        OSP_Stats_Vote("Fail", NULL, NULL);
    }
}

// gamex86.dll: 10020CFB..10020D83
// gamei386.so: 000591DC..0005926F
void OSP_clearVotes(void)
{
    int         i;

    vote_inprogress = 0;
    vote_item = 0;
    vote_yea = 0;
    vote_nay = 0;
    vote_referee = 0;

    // of everybody, also of those who are loading the next level, and of whoever has
    // dropped out and may come back
    for (i = 0; i < game.maxclients; i++)
        game.clients[i].resp.osp_r2d8 = 0;
    for (i = 0; i < q_countof(saved_clients); i++)
        saved_clients[i].resp.osp_r2d8 = 0;
}

// Describe the vote that is currently running in one line and print it, either
// to one client or to everybody.  vote_item's encoding here is the vote's own,
// not resp.osp_r254's.
// gamex86.dll: 10020D83..100211F3
// gamei386.so: 00059270..0005970F
void OSP_voteinfo(edict_t *ent, bool broadcast)
{
    char    scratch[256];
    int     t;
    edict_t *cp;

    Q_strlcpy(scratch, "Vote error, invalid vote item active", sizeof(scratch));

    if (vote_item == 0x10) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set the \"hook\" to DISABLED", sizeof(scratch));
        else
            Q_strlcpy(scratch, "Set the \"hook\" to ENABLED", sizeof(scratch));
    } else if (vote_item == 0x800) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set all \"runes\" to DISABLED", sizeof(scratch));
        else
            Q_strlcpy(scratch, "Set all \"runes\" to ENABLED", sizeof(scratch));
    } else if (vote_item == 4) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set the \"timelimit\" to OFF", sizeof(scratch));
        else
            Q_snprintf(scratch, sizeof(scratch), "Set \"timelimit\" to %d minute(s)",
                    Q_atoi(vote_value));
    } else if (vote_item == 8) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set the \"fraglimit\" to NONE", sizeof(scratch));
        else
            Q_snprintf(scratch, sizeof(scratch), "Set \"fraglimit\" to %d frag(s)",
                    Q_atoi(vote_value));
    } else if (vote_item == 1)
        Q_snprintf(scratch, sizeof(scratch), "Change current map to \"%s\"", vote_value);
    else if (vote_item == 2)
        Q_snprintf(scratch, sizeof(scratch), "Change current server config to \"%s\"", vote_value);
    else if (vote_item == 0x20)
        OSP_listItems(scratch);
    else if (vote_item == 0x40) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set the BFG to DISABLED", sizeof(scratch));
        else
            Q_strlcpy(scratch, "Set the BFG to ENABLED", sizeof(scratch));
    } else if (vote_item == 0x80) {
        if (!Q_atoi(vote_value))
            Q_strlcpy(scratch, "Set the Quad to DISABLED", sizeof(scratch));
        else
            Q_strlcpy(scratch, "Set the Quad to ENABLED", sizeof(scratch));
    } else if (vote_item == 0x1000) {
        for (t = 1; t <= game.maxclients; t++) {
            cp = g_edicts + t;

            if (!cp->inuse || !cp->client ||
                cp->client->resp.clientid != Q_atoi(vote_value))
                continue;

            Q_snprintf(scratch, sizeof(scratch), "Kick Player: %s", cp->client->pers.netname);
            break;
        }
    } else if (vote_item == 0x100)
        Q_strlcpy(scratch, "Add 1 Gladiator bot.", sizeof(scratch));
    else if (vote_item == 0x200) {
        if (Q_atoi(vote_value) == 1)
            Q_strlcpy(scratch, "Add 1 Gladiator bot.", sizeof(scratch));
        else
            Q_snprintf(scratch, sizeof(scratch), "Add %d Gladiator bots.", Q_atoi(vote_value));
    } else if (vote_item == 0x400) {
        if (Q_atoi(vote_value) == 1)
            Q_strlcpy(scratch, "Remove 1 Gladiator bot.", sizeof(scratch));
        else
            Q_snprintf(scratch, sizeof(scratch), "Remove %d Gladiator bots.", Q_atoi(vote_value));
    } else
        Q_strlcpy(scratch, "Vote error, invalid vote item active", sizeof(scratch));

    if (!broadcast) {
        gi.cprintf(ent, PRINT_HIGH, "Proposal: %s\n", scratch);
        gi.cprintf(ent, PRINT_CHAT, "Type \"yes\" at console to accept.\n");
        gi.cprintf(ent, PRINT_CHAT, "Type \"no\" at console to decline.\n");
    } else {
        gi.bprintf(PRINT_HIGH, "Proposal: %s\n", scratch);
        gi.bprintf(PRINT_CHAT, "Type \"yes\" at console to accept.\n");
        gi.bprintf(PRINT_CHAT, "Type \"no\" at console to decline.\n");
    }
}

// Turn a staged item-toggle vote value into the human-readable list of the
// toggles it would actually CHANGE -- each arm compares the requested bit
// against what is in force and says nothing when they already agree.  Built
// into a local and copied out at the end, so the caller's buffer need not be
// terminated first.
// gamex86.dll: 100211F3..100218DF
// gamei386.so: 00059710..00059E6B
void OSP_listItems(char *out)
{
    char    buf[256];
    int     found;
    cvar_t  *a_bfg;
    cvar_t  *a_pshield;
    cvar_t  *a_Quad;
    cvar_t  *a_invul;
    cvar_t  *team_hself;
    cvar_t  *ffa_hself;
    int     mask;
    int     dmf;

    found = 0;

    a_bfg = gi.cvar("allow_bfg", "1", 0);
    a_pshield = gi.cvar("allow_item_powershield", "1", 0);
    a_Quad = gi.cvar("allow_item_quad", "1", 0);
    a_invul = gi.cvar("allow_item_invul", "1", 0);
    team_hself = gi.cvar("team_hurtself", "1", 0);
    ffa_hself = gi.cvar("ffa_hurtself", "1", 0);

    buf[0] = 0;
    mask = Q_atoi(vote_value);

    if (mask & 1) {
        if (!(int)a_Quad->value) {
            strcat(buf, " quad ON");
            found = 1;
        }
    } else if ((int)a_Quad->value) {
        strcat(buf, " quad OFF");
        found = 1;
    }

    if (mask & 2) {
        if (!(int)a_invul->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " invul ON");
            found = 1;
        }
    } else if ((int)a_invul->value) {
        if (found)
            strcat(buf, ",");
        strcat(buf, " invul OFF");
        found = 1;
    }

    if (mask & 8) {
        if (!(int)a_bfg->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " bfg ON");
            found = 1;
        }
    } else if ((int)a_bfg->value) {
        if (found)
            strcat(buf, ",");
        strcat(buf, " bfg OFF");
        found = 1;
    }

    if (mask & 0x10) {
        if (!(int)a_pshield->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " power armor ON");
            found = 1;
        }
    } else if ((int)a_pshield->value) {
        if (found)
            strcat(buf, ",");
        strcat(buf, " power armor OFF");
        found = 1;
    }

    if (m_mode > 1) {
        if (mask & 0x40) {
            if (!(int)team_hself->value) {
                if (found)
                    strcat(buf, ",");
                strcat(buf, " self damage ON");
                found = 1;
            }
        } else if ((int)team_hself->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " self damage OFF");
            found = 1;
        }

    } else {
        if (mask & 0x40) {
            if (!(int)ffa_hself->value) {
                if (found)
                    strcat(buf, ",");
                strcat(buf, " self damage ON");
                found = 1;
            }
        } else if ((int)ffa_hself->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " self damage OFF");
            found = 1;
        }

    }

    if (m_mode == 2) {
        if (mask & 0x80) {
            if (!(int)team_hurtteam->value) {
                if (found)
                    strcat(buf, ",");
                strcat(buf, " team damage ON");
                found = 1;
            }
        } else if ((int)team_hurtteam->value) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " team damage OFF");
            found = 1;
        }

    }

    dmf = (int)dmflags->value;

    if (mask & 4) {
        if (!(dmf & DF_QUAD_DROP)) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " quad drop ON");
            found = 1;
        }
    } else if (dmf & DF_QUAD_DROP) {
        if (found)
            strcat(buf, ",");
        strcat(buf, " quad drop OFF");
        found = 1;
    }

    if (mask & 0x20) {
        if (!(dmf & DF_WEAPONS_STAY)) {
            if (found)
                strcat(buf, ",");
            strcat(buf, " weapons STAY");
            found = 1;
        }
    } else if (dmf & DF_WEAPONS_STAY) {
        if (found)
            strcat(buf, ",");
        strcat(buf, " weapons DONT STAY");
        found = 1;
    }

    Q_strlcpy(out, buf, sizeof(buf));
}

// "time" -- call a time-out, or a time-in on a match you paused yourself.
// Team play spends the team's allowance (teams[].osp_m10c), 1v1 the player's
// own (resp.osp_r2d0).  The time-in announcement really is printed three times
// over; that is the target's own.
// gamex86.dll: 100218DF..10021D33
// gamei386.so: 00059E6C..0005A312
void OSP_playertime_cmd(edict_t *ent)
{
    int     t;
    int     team;
    edict_t *cli;

    team = ent->client->resp.team;

    if (m_mode == 2 && ent->osp_e39c && !ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Refs can't call timeouts.  Use r_mpause to pause match.\n");
        return;
    }

    if (match_paused == 1)
        return;
    if (m_mode < 2 ||
        (ent->client->resp.entered != ENTERED_ENTERED && !ent->osp_e39c))
        return;

    if (!ent->client->resp.osp_r2c4 && m_mode == 2 && !ent->osp_e39c) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Only team captains can call a timeout\n");
        return;
    }

    if (match_paused && who_paused != -1 && who_paused != ent - g_edicts &&
        !ent->osp_e39c) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you cannot unpause a match that you didn't pause.\n");
        return;
    }

    if (sync_stat < 4) {
        gi.cprintf(ent, PRINT_HIGH, "Can't pause a match during warmup.\n");
        return;
    }

    if (!match_paused && m_mode == 2 && !teams[team].osp_m10c) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you team has no more timeouts to call.\n");
        return;
    }

    if (!match_paused && m_mode == 3 && !ent->client->resp.osp_r2d0) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you have no more timeouts to call.\n");
        return;
    }

    if (m_mode == 2) {
        if (!match_paused) {
            for (t = 1; t <= game.maxclients; t++) {
                cli = g_edicts + t;

                if (!cli->inuse || !cli->client)
                    continue;

                gi.centerprintf(cli, "Time-Out called by %s of team \"%s\"\n",
                                ent->client->pers.netname,
                                teams[team].netname);
                gi.cprintf(cli, PRINT_CHAT,
                           "Time-Out called by %s of team \"%s\"\n",
                           ent->client->pers.netname, teams[team].netname);
            }
        } else {
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
        }
    }

    if (m_mode == 3) {
        if (!match_paused) {
            for (t = 1; t <= game.maxclients; t++) {
                cli = g_edicts + t;

                if (!cli->inuse || !cli->client)
                    continue;

                gi.centerprintf(cli, "Time-Out called by %s\n",
                                ent->client->pers.netname);
                gi.cprintf(cli, PRINT_CHAT, "Time-Out called by %s\n",
                           ent->client->pers.netname);
            }
        } else {
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
            gi.bprintf(PRINT_CHAT, "Time-In called by %s\n",
                       ent->client->pers.netname);
        }
    }

    if (!match_paused) {
        match_paused = 1;
        pause_time = match_pausetime->value;
        who_paused = ent - g_edicts;

        if (m_mode == 2)
            teams[team].osp_m10c--;
        else
            ent->client->resp.osp_r2d0--;
    } else
        match_paused = 3;
}

// gamex86.dll: 10021D33..10021E14
// gamei386.so: 0005A314..0005A3BB
void OSP_hud_cmd(edict_t *ent)
{
    if (ent->client->resp.osp_r00c > 1)
        ent->client->resp.osp_r00c = 1;
    else if (ent->client->resp.osp_r00c < 0)
        ent->client->resp.osp_r00c = 0;
    ent->client->resp.osp_r00c = 1 - ent->client->resp.osp_r00c;

    if (m_mode < 2) {
        if (!ent->client->resp.osp_r00c)
            OSP_clientConfigString(ent, CS_STATUSBAR, dm_statusbar);
        else
            OSP_clientConfigString(ent, CS_STATUSBAR, dm_statusbar_alt);
    } else {
        if (!ent->client->resp.osp_r00c)
            OSP_clientConfigString(ent, CS_STATUSBAR, team_statusbar);
        else
            OSP_clientConfigString(ent, CS_STATUSBAR, team_statusbar_alt);
    }
}

// gamex86.dll: 10021E14..10021E82
// gamei386.so: 0005A3BC..0005A441
void OSP_oldscores_cmd(edict_t *ent)
{
    if (!old_scores[0]) {
        gi.cprintf(ent, PRINT_HIGH, "No previous match to view!\n");
        return;
    }

    gi.WriteByte(svc_layout);
    gi.WriteString(old_scores);
    gi.unicast(ent, false);
    ent->client->resp.osp_r24c = 1;
    ent->client->showscores = true;
}

// gamex86.dll: 10021E82..10021FE7
// gamei386.so: 0005A444..0005A5A2
void OSP_muzzle_cmd(edict_t *ent)
{
    int     mode;

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: %s <mode>\nModes:\n", gi.argv(0));
        gi.cprintf(ent, PRINT_HIGH, " %d - Accept all chats.\n", 0);
        gi.cprintf(ent, PRINT_HIGH, " %d - Ignore observers.\n", 1);
        if (m_mode == 2)
            gi.cprintf(ent, PRINT_HIGH, " %d - Ignore opposing team.\n", 2);
        gi.cprintf(ent, PRINT_HIGH, " %d - Ignore all clients.\n\n", 3);
        gi.cprintf(ent, PRINT_HIGH,
                   " ----> You're currently set to mode \"%d\"\n\n",
                   ent->client->resp.osp_r0b0);
        return;
    }

    if (!(mode = ent->client->resp.osp_r0b0 =
                     Q_atoi(gi.argv(1))))
        gi.cprintf(ent, PRINT_HIGH, "Accepting all client chat messages.\n");
    else if (mode == 1)
        gi.cprintf(ent, PRINT_HIGH, "Ignoring all observer chat messages.\n");
    else if (mode == 2)
        gi.cprintf(ent, PRINT_HIGH, "Ignoring all opposing team chat messages.\n");
    else {
        gi.cprintf(ent, PRINT_HIGH, "Ignoring ALL chat messages.\n");
        ent->client->resp.osp_r0b0 = 3;
    }
}

// Whether anybody can connect as a referee, which takes a password.
bool OSP_takesReferees(void)
{
    return (int)referee_enable->value && referee_password->string[0] &&
           strcmp(referee_password->string, "none");
}

// gamex86.dll: 10021FE7..10022150
// gamei386.so: 0005A5A4..0005A774
void OSP_isreferee_cmd(edict_t *ent)
{
    // This is the answer to a question, and the question is asked once a level.  v2.75
    // took any number of answers, so that somebody could try out passwords as fast as the
    // server reads, and nothing in the log said so.
    if (!ent->client->resp.osp_asked)
        return;
    ent->client->resp.osp_asked = false;

    if (!OSP_takesReferees()) {
        if (gi.argc() == 3)
            gi.cprintf(ent, PRINT_HIGH, "Referee status disabled.\n");
        ent->osp_e39c = 0;
        return;
    }

    if (gi.argc() == 1) {
        ent->osp_e39c = 0;
        return;
    }

    if (strcmp(gi.argv(1), "1")) {
        ent->osp_e39c = 0;
        return;
    }

    // A prefix compare authenticated anything starting with the password,
    // and a mismatch used to drop the client outright -- so a stale
    // ref_passwd in a config locked its owner out of the server.  Neither is
    // wanted: compare the whole string and just decline.
    if (strcmp(referee_password->string, gi.argv(2))) {
        ent->osp_e39c = 0;
        if (server_log) {
            OSP_getPlayerAddr(ent);
            OSP_logAdminLog("Referee_Fail: %s (%s) [%s]",
                            ent->client->pers.netname, gi.argv(2),
                            ent->osp_e37c);
        }
        return;
    }

    gi.bprintf(PRINT_HIGH, "** Referee %s joined the match!\n",
               ent->client->pers.greenname);
    // Whoever is playing already, because they dropped out of this match and are back
    // in their place, plays on, like a player who types `referee <password>`.
    ent->osp_e39c = ent->client->resp.entered == ENTERED_ENTERED ? 2 : 1;
    ent->client->resp.osp_r02c = 1;

    // They were put in line when they arrived, and would hold up everybody behind them.
    if (m_mode == 3 && ent->osp_e39c == 1)
        OSP_1v1Remove(ent, 1);
}

// "referee <password>".  Either referee_password or the server's own
// rcon_password will do, and either being unset or literally "none" takes it
// out of play -- so the mode is only available when at least one of the two is
// a real password.  Every outcome is logged to the admin log with the player's
// address, which OSP_getPlayerAddr writes into ent->osp_e37c.
// gamex86.dll: 10022150..100224E7
// gamei386.so: 0005A774..0005AB42
void OSP_referee_cmd(edict_t *ent)
{
    cvar_t  *rcon;

    rcon = gi.cvar("rcon_password", NULL, 0);

    if (ent->osp_e39c) {
        OSP_adminMenu(ent);
        return;
    }

    if (!(int)referee_enable->value ||
        (!(rcon && rcon->string[0] && strcmp(rcon->string, "none")) &&
         !(referee_password && referee_password->string[0] &&
           strcmp(referee_password->string, "none")))) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Referee mode is disabled on this server.\n");

        if (server_log) {
            OSP_getPlayerAddr(ent);
            OSP_logAdminLog("Referee_Attempt: %s (%s) [%s]",
                            ent->client->pers.netname, gi.argv(1),
                            ent->osp_e37c);
        }

        return;
    }

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: referee <password>\n\n");
        return;
    }

    // Neither password matches at all: log the attempt and stop.
    if (referee_password && referee_password->string[0] &&
        strcmp(referee_password->string, gi.argv(1)) &&
        rcon && rcon->string[0] && strcmp(rcon->string, gi.argv(1))) {
        if (server_log) {
            OSP_getPlayerAddr(ent);
            OSP_logAdminLog("Referee_Fail: %s (%s) [%s]",
                            ent->client->pers.netname, gi.argv(1),
                            ent->osp_e37c);
        }

        gi.cprintf(ent, PRINT_HIGH, "Password incorrect.\n");
        return;
    }

    if ((referee_password && referee_password->string[0] &&
         !strcmp(referee_password->string, gi.argv(1)) &&
         strcmp(referee_password->string, "none")) ||
        (rcon && rcon->string[0] && !strcmp(rcon->string, gi.argv(1)) &&
         strcmp(rcon->string, "none"))) {
        gi.bprintf(PRINT_HIGH, "%s now has referee status.\n",
                   ent->client->pers.greenname);
        gi.cprintf(ent, PRINT_HIGH,
                   "\nType \"r_help\" for listing of ref commands.\n\n");
        ent->osp_e39c = 2;

        if (server_log) {
            OSP_getPlayerAddr(ent);
            OSP_logAdminLog("Referee_Enable: %s [%s]",
                            ent->client->pers.netname, ent->osp_e37c);
        }

        OSP_adminMenu(ent);
        return;
    }

    gi.cprintf(ent, PRINT_HIGH, "Password incorrect.\n");

    if (server_log) {
        OSP_getPlayerAddr(ent);
        OSP_logAdminLog("Referee_Fail2: %s (%s) [%s]",
                        ent->client->pers.netname, gi.argv(1),
                        ent->osp_e37c);
    }
}

// gamex86.dll: 100224E7..10022647
// gamei386.so: 0005AB44..0005AC96
void OSP_rhelp_cmd(edict_t *ent)
{
    gi.cprintf(ent, PRINT_HIGH, "Available REFEREE commands:\n\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_kick <player_name>: Disconnects <player_name>\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_mpause: Pause/Unpause a match in progress\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_map <mapname>: Loads map <mapname>, if in the map queue\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_timelimit <min>: Sets the timelimit to <min>\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_fraglimit <frags>: Sets the fraglimit to <frags>\n");
    if (m_mode > 0 && sync_stat < 4) {
        gi.cprintf(ent, PRINT_HIGH, "  r_allready: Sets all active clients to \"ready\"\n");
        gi.cprintf(ent, PRINT_HIGH, "  r_allnotready: Set all active clients to \"notready\"\n");
    }
    if (m_mode > 0)
        gi.cprintf(ent, PRINT_HIGH, "  r_stopmatch: Stops a match in progress\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_plist: Lists info on all active players.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_ban <name|id>: Bans a playername.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_banaddr <addr>: Bans an address range.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_unban <name>: Unbans a player name.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_unbanaddr <addr>: Unbans an address range.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_banlist: Lists all active bans.\n");
    gi.cprintf(ent, PRINT_HIGH, "  r_help: This help screen\n\n");
}

// gamex86.dll: 10022647..100227BA
// gamei386.so: 0005AC98..0005ADF7
void OSP_rkick_cmd(edict_t *ent)
{
    edict_t     *victim;

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_kick <player_name>\n\n");
        return;
    }

    victim = OSP_findPlayer(OSP_args());
    if (!victim) {
        gi.cprintf(ent, PRINT_HIGH, "Player \"%s\" is not logged on.\n",
                   OSP_args());
        return;
    }

    if (victim == ent) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, you can't kick yourself!\n");
        return;
    }

    gi.bprintf(PRINT_CHAT, "%s has been kicked!\n",
               victim->client->pers.netname);
    if (server_log) {
        OSP_getPlayerAddr(victim);
        OSP_logAdminLog("Referee_Kick: %s -> %s [%s]",
                        ent->client->pers.netname,
                        victim->client->pers.netname, victim->osp_e37c);
    }

    if (victim->flags & FL_OSP_NOCMD) {
        OSP_removeBots(1, victim->client->pers.netname);
        return;
    }

    // `observe` would put somebody who is watching into the game.
    if (victim->client->resp.entered == ENTERED_ENTERED)
        OSP_startObserve(victim);
    OSP_throwOut(victim);
}

// gamex86.dll: 100227BA..10022873
// gamei386.so: 0005ADF8..0005AED2
void OSP_rmpause_cmd(void)
{
    int         i;
    edict_t     *ent;

    if (server_log)
        OSP_logAdminLog("Referee_Pause");

    if (!match_paused) {
        match_paused = 1;
        pause_time = 0;
        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;
            if (!ent->inuse || !ent->client)
                continue;
            gi.centerprintf(ent, "Match paused by referee.\n");
            gi.cprintf(ent, PRINT_CHAT, "Match paused by referee.\n");
        }
    } else
        match_paused = 3;
}

// gamex86.dll: 10022873..10022945
// gamei386.so: 0005AED4..0005AFD1
void OSP_rmap_cmd(edict_t *ent)
{
    if (gi.argc() == 1)
        OSP_mapList(ent);

    if (gi.argc() != 2) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_map <mapname>\n\n");
        return;
    }

    if (server_log)
        OSP_logAdminLog("Referee_Map: %s (%s)", ent->client->pers.netname,
                        gi.argv(1));

    if (OSP_mapExists(ent, gi.argv(1), true)) {
        sl_SoftGameEnd(&gi, level);
        OSP_Stats_MatchEnd("referee map change");
        manual_map = 1;
        EndDMLevel();
    }
}

// gamex86.dll: 10022945..10022AC1
// gamei386.so: 0005AFD4..0005B1C3
void OSP_rtimelimit_cmd(edict_t *ent)
{
    char        num[32];
    int         setval;

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Current match timelimit: %d\n\n",
                   (int)timelimit->value);
        return;
    }

    if (gi.argc() != 2 || Q_atoi(gi.argv(1)) < 0) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_timelimit <time in minutes>\n\n");
        return;
    }

    setval = Q_atoi(gi.argv(1));
    if (setval < 0)
        setval = 0;
    if (setval > (int)menu_maxtime->value)
        setval = (int)menu_maxtime->value;

    Q_snprintf(num, sizeof(num), "%d", setval);
    gi.cvar_set("timelimit", num);
    Q_strlcpy(default_timelimit, num, sizeof(default_timelimit));
    OSP_setShowParams();

    if (!Q_atoi(num))
        gi.bprintf(PRINT_HIGH, "Match timelimit disabled.\n");
    else if (Q_atoi(num) == 1)
        gi.bprintf(PRINT_HIGH, "Match timelimit changed to 1 minute.\n");
    else
        gi.bprintf(PRINT_HIGH, "Match timelimit changed to %s minutes.\n", num);

    if (server_log)
        OSP_logAdminLog("Referee_Timelimit: %s -> %s",
                        ent->client->pers.netname, num);
}

// gamex86.dll: 10022AC1..10022C3D
// gamei386.so: 0005B1C4..0005B3B3
void OSP_rfraglimit_cmd(edict_t *ent)
{
    char        num[32];
    int         setval;

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Current match fraglimit: %d\n\n",
                   (int)fraglimit->value);
        return;
    }

    if (gi.argc() != 2 || Q_atoi(gi.argv(1)) < 0) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_fraglimit <frags>\n\n");
        return;
    }

    setval = Q_atoi(gi.argv(1));
    if (setval < 0)
        setval = 0;
    if (setval > (int)menu_maxfrag->value)
        setval = (int)menu_maxfrag->value;

    Q_snprintf(num, sizeof(num), "%d", setval);
    gi.cvar_set("fraglimit", num);
    Q_strlcpy(default_fraglimit, num, sizeof(default_fraglimit));
    OSP_setShowParams();

    if (!Q_atoi(num))
        gi.bprintf(PRINT_HIGH, "Match fraglimit disabled.\n");
    else if (Q_atoi(num) == 1)
        gi.bprintf(PRINT_HIGH, "Match fraglimit changed to 1 frag.\n");
    else
        gi.bprintf(PRINT_HIGH, "Match fraglimit changed to %s frags.\n", num);

    if (server_log)
        OSP_logAdminLog("Referee_Fraglimit: %s -> %s",
                        ent->client->pers.netname, num);
}

// gamex86.dll: 10022C3D..10022DAF
// gamei386.so: 0005B3B4..0005B52B
void OSP_rstopmatch_cmd(edict_t *ent)
{
    int         i;

    if (sync_stat != 4) {
        if (ent)
            gi.cprintf(ent, PRINT_HIGH,
                       "There is no match in progress to stop.\n");
        else
            gi.dprintf("There is no match in progress to stop.\n");
        return;
    }

    // v2.75 left it on, and then nobody could move in the warmup either.
    OSP_endPause();

    if (m_mode > 1) {
        for (i = 0; i < 2; i++) {
            teams[i].osp_m0f8 = 0;
            teams[i].osp_m0f4 = 0;
            teams[i].osp_m100 = 0;
            teams[i].osp_m0fc = 0;
            teams[i].osp_m104 = 0;
            teams[i].osp_m108 = 0;
            teams[i].osp_m124 = 0;
        }
    }

    if (ent)
        gi.bprintf(PRINT_CHAT, "Match terminated by referee!!\n");
    else
        gi.bprintf(PRINT_CHAT, "Match terminated by console!!\n");

    OSP_allnotready_svcmd(false);
    OSP_clearClients();

    if (server_log) {
        if (ent)
            OSP_logAdminLog("Referee_Stopmatch: %s",
                            ent->client->pers.netname);
        else
            OSP_logAdminLog("Referee_Stopmatch: (in console)");
    }
}

// gamex86.dll: 10022DAF..10022DC0
// gamei386.so: 0005B52C..0005B549
void OSP_rbanlist_cmd(edict_t *ent)
{
    OSP_listbans(ent);
}

// gamex86.dll: 10022DC0..10023059
// gamei386.so: 0005B54C..0005B78C
void OSP_rban_cmd(edict_t *ent, char *who)
{
    char        bname[16];
    edict_t     *victim;
    int         ret;

    if (!who || !who[0]) {
        if (gi.argc() < 2) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Usage: r_ban <player_name|player_id>\n");
            return;
        }
        Q_strlcpy(bname, OSP_args(), sizeof(bname));
    } else
        Q_strlcpy(bname, who, sizeof(bname));
    if (!bname[0]) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_ban <player_name|player_id>\n");
        return;
    }
    victim = OSP_findPlayer(bname);

    if (!victim) {
        ret = OSP_addBan(bname, NULL);
        if (!ret)
            gi.cprintf(ent, PRINT_HIGH, "Player \"%s\" already in ban list!\n",
                       bname);
        else if (ret == -1)
            gi.cprintf(ent, PRINT_HIGH,
                       "Ban list full, player \"%s\" not added!\n", bname);
        else
            gi.cprintf(ent, PRINT_HIGH,
                       "Player \"%s\" added to ban list (name only).\n", bname);
        if (server_log)
            OSP_logAdminLog("Referee_Ban: %s -> %s (plain)",
                            ent->client->pers.netname, bname);
        return;
    }

    if (victim == ent) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, you can't ban yourself!\n");
        return;
    }

    if (victim->flags & FL_OSP_BOT) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, you can't ban bots!\n");
        return;
    }

    Q_strlcpy(bname, victim->client->pers.netname, sizeof(bname));
    OSP_getPlayerAddr(victim);
    ret = OSP_addBan(bname, victim->osp_e37c);
    if (ret == -1) {
        gi.cprintf(ent, PRINT_HIGH, "Ban list full, player \"%s\" not added!\n",
                   bname);
        return;
    }
    // Whoever is on the list goes, and it doesn't matter since when, or that there was no
    // room for their address.  v2.75 let them play on.
    if (!ret)
        gi.cprintf(ent, PRINT_HIGH, "Player \"%s\" already in ban list!\n",
                   bname);
    else if (ret == -2)
        gi.cprintf(ent, PRINT_HIGH,
                   "Ban list full, player \"%s\" added, but not address!\n",
                   bname);
    else
        gi.cprintf(ent, PRINT_HIGH, "Player \"%s\" added to ban list.\n", bname);
    if (server_log)
        OSP_logAdminLog("Referee_Ban: %s -> %s [%s]",
                        ent->client->pers.netname, bname, victim->osp_e37c);
    gi.bprintf(PRINT_CHAT, "%s has been banned!\n", bname);
    OSP_throwOut(victim);
}

// gamex86.dll: 10023059..10023203
// gamei386.so: 0005B78C..0005B955
void OSP_rbanaddr_cmd(edict_t *ent)
{
    char        banip[MAX_ADDRESS];
    edict_t     *e;
    int         i;

    OSP_plainAddress(banip, gi.argv(1), sizeof(banip));
    if (!banip[0] || strspn(banip, "0123456789abcdefABCDEF.:") != strlen(banip)) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_banaddr <address>\n");
        return;
    }

    i = OSP_addBan(NULL, banip);
    if (!i) {
        gi.cprintf(ent, PRINT_HIGH, "Address \"%s\" already in ban list!\n",
                   banip);
        return;
    }
    if (i == -1) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Ban list full, address \"%s\" not added!\n", banip);
        return;
    }

    gi.cprintf(ent, PRINT_HIGH, "Address \"%s\" added to ban list.\n", banip);
    if (server_log)
        OSP_logAdminLog("Referee_BanAddress: %s -> %s",
                        ent->client->pers.netname, banip);

    // Those go that the list would turn away, and no others: v2.75 threw out 1.2.3.40
    // together with 1.2.3.4.  The referee stays in any case, to take it back.
    for (i = 1; i <= game.maxclients; i++) {
        e = g_edicts + i;
        if (e == ent || !e->inuse || !e->client || !e->client->pers.connected ||
            (e->flags & FL_OSP_BOT))
            continue;

        OSP_getPlayerAddr(e);
        if (!OSP_addrMatch(e->osp_e37c, banip))
            continue;

        gi.bprintf(PRINT_CHAT, "%s has been banned!\n",
                   e->client->pers.netname);
        OSP_throwOut(e);
    }
}

// gamex86.dll: 10023203..100232B3
// gamei386.so: 0005B958..0005BA30
void OSP_runban_cmd(edict_t *ent)
{
    char        name[16];

    Q_strlcpy(name, OSP_args(), sizeof(name));
    if (!name[0]) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_unban <player_name>\n");
        return;
    }

    if (OSP_removeBan(name, NULL)) {
        gi.cprintf(ent, PRINT_HIGH, "Playername \"%s\" removed from ban list.\n",
                   name);
        if (server_log)
            OSP_logAdminLog("Referee_Unban: %s -> %s",
                            ent->client->pers.netname, name);
    } else
        gi.cprintf(ent, PRINT_HIGH, "Playername \"%s\" not found in ban list!\n",
                   name);
}

// gamex86.dll: 100232B3..10023368
// gamei386.so: 0005BA30..0005BB0E
void OSP_runbanaddr_cmd(edict_t *ent)
{
    char        addr[MAX_ADDRESS];

    OSP_plainAddress(addr, gi.argv(1), sizeof(addr));
    if (!addr[0]) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: r_unbanaddr <address>\n");
        return;
    }

    if (OSP_removeBan(NULL, addr)) {
        gi.cprintf(ent, PRINT_HIGH, "Address \"%s\" removed from ban list.\n",
                   addr);
        if (server_log)
            OSP_logAdminLog("Referee_UnbanAddress: %s -> %s",
                            ent->client->pers.netname, addr);
    } else
        gi.cprintf(ent, PRINT_HIGH, "Address \"%s\" not found in ban list!\n",
                   addr);
}

// gamex86.dll: 10023368..100233EC
// gamei386.so: 0005BB10..0005BB92
void OSP_allready_svcmd(void)
{
    int         i;
    edict_t     *ent;

    if (sync_stat == 4)
        return;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client ||
            ent->client->resp.entered != ENTERED_ENTERED)
            continue;
        ent->client->resp.osp_r20c = 1;
    }

    OSP_setShowParams();
    OSP_CheckReady();
}

// gamex86.dll: 100233EC..10023565
// gamei386.so: 0005BB94..0005BD2C
void OSP_allnotready_svcmd(bool announce)
{
    edict_t     *e;
    int         i;

    for (i = 1; i <= game.maxclients; i++) {
        e = g_edicts + i;
        if (!e->inuse || !e->client)
            continue;

        if (m_mode < 2)
            e->client->ps.stats[20] = 0;
        e->client->ps.stats[17] = 0;
        e->client->resp.osp_r20c = 0;
        e->client->resp.score = 0;
        e->client->resp.osp_r014 = 0;
        e->client->resp.osp_r2c0 = 0;
        e->client->resp.osp_r028 = 0;
        // and of those who watch just now, what is kept for when they play again:
        // with v2.75 they went into the next match with the frags of this one
        e->client->resp.osp_r248 = 0;
        e->client->resp.osp_r2d4 = 0;
    }

    if (m_mode < 2)
        gi.configstring(CS_OSP_STATUS_DM, "  WARMUP");
    else {
        gi.configstring(CS_OSP_SCORE(0), "       WARMUP");
        gi.configstring(CS_OSP_SCORE(1), "       WARMUP");
        if (m_mode == 2) {
            gi.cvar_set("Score_A", "WARMUP");
            gi.cvar_set("Score_B", "WARMUP");
        }
    }

    if (announce)
        gi.bprintf(PRINT_HIGH, "All clients set to NOT ready!\n");

    sync_stat = 0;
    OSP_DoRankSort();
    gi.cvar_set("time_remaining", "WARMUP");
}

// gamex86.dll: 10023565..100235C0
// gamei386.so: 0005BD2C..0005BD97
void OSP_playerlist_svcmd(void)
{
    cvar_t      *pfile;

    pfile = gi.cvar("player_file", "players.txt", 0);
    if (gi.argc() >= 3)
        OSP_loadPlayers(gi.argv(2));
    else
        OSP_loadPlayers(pfile->string);
}
