// osp_teams.c -- <INVENTED FILENAME>. Team play: joining, leaving, the 1v1
// queue, per-team frag accounting and the team client commands.
//
// A client is sent its OWN team's configstring from the plain team name and
// the OTHER team's from the green one; the asymmetry is deliberate.

#include "g_local.h"
#include "bl_main.h"
#include "bl_redirgi.h"
#include "bl_spawn.h"

static bool OSP_1v1Slot(edict_t *ent, int team);

int overtime_timer;
team_t  teams[2];
int frag_offset;

/*
==============
OSP_stripStuffChars

A player-controlled token (a team skin or team name) is later delivered to the
OTHER clients on the team through svc_stufftext -- e.g. "skin %s" or
"set default_teamname \"%s\"".  The receiving client executes that text as a
console command line, where ';' and a newline separate commands, '"' delimits
arguments and '$' triggers macro expansion.  Left unfiltered, a value such as
  teamskin "x;quit"
injects arbitrary console commands into every teammate's client.  Strip those
bytes in place, at each point untrusted text first enters teams[].skin /
teams[].netname, so every downstream stufftext site is safe.  Forward slash is
kept on purpose: it is legitimate in a skin path ("male/grunt").
==============
*/
void OSP_stripStuffChars(char *s)
{
    char    *w = s;

    for (; *s; s++) {
        if ((unsigned char)*s < 0x20 || (unsigned char)*s == 0x7f)
            continue;                           /* control, incl. \n \r \t */
        if (*s == ';' || *s == '"' || *s == '$' || *s == '\\')
            continue;                           /* separators / quote / macro */
        *w++ = *s;
    }
    *w = 0;
}

/*
==============
OSP_teamNameFor

resp.team is 2 for a client on no team, so every read of teams[] indexed by it
needs a range test.  This is that test, once.
==============
*/
const char *OSP_teamNameFor(int team)
{
    if (team == 0 || team == 1)
        return teams[team].netname;
    return "no team";
}

// gamex86.dll: 100373C0..10037447
// gamei386.so: 00063780..000637EF
int OSP_teamCount(int team)
{
    int         i;
    int         count;

    count = 0;
    for (i = 1; i <= game.maxclients; i++) {
        if (!g_edicts[i].inuse || !g_edicts[i].client ||
            g_edicts[i].client->resp.team != team)
            continue;

        count++;
    }
    return count;
}

// gamex86.dll: 10037447..100374ED
// gamei386.so: 000637F0..00063868
int OSP_teamReady(int team)
{
    int         i;
    int         count;

    count = 0;
    for (i = 1; i <= game.maxclients; i++) {
        if (!g_edicts[i].inuse || !g_edicts[i].client ||
            g_edicts[i].client->resp.team != team)
            continue;

        if (g_edicts[i].client->resp.osp_r20c)
            count++;
    }
    return count;
}

// Whether a team is locked for somebody.  It is not for those whom its captain has
// invited, or who know its joincode.  v2.75 took any invitation, the other team's
// as well.
bool OSP_isLockedOut(edict_t *ent, int team)
{
    return teams[team].osp_m0f4 && ent->client->resp.osp_r078 != team + 1;
}

// Call a team something else.  Its members see the plain name, and everybody else
// the green one.
static void OSP_nameTeam(int team, const char *name)
{
    char        nick[16];
    char        cell[32];
    int         i;

    // `name` may be what one of the two is called now.
    Q_strlcpy(nick, name, sizeof(nick));
    if (strcmp(teams[team].netname, nick))
        OSP_Stats_TeamRename(teams[team].netname, nick);

    Q_strlcpy(teams[team].netname, nick, sizeof(teams[team].netname));
    Q_strlcpy(teams[team].greenname, nick, sizeof(teams[team].greenname));
    for (i = 0; teams[team].greenname[i]; i++)
        teams[team].greenname[i] += 128;

    Q_snprintf(cell, sizeof(cell), "%15s", teams[team].greenname);
    gi.configstring(CS_OSP_TEAM(team), cell);
}

// Whether somebody can go onto a team, by its name, by its joincode or from the menu,
// and says why if they cannot.  v2.75 let whoever was invited or had the joincode onto a
// team that was full, and with match_latejoin 3 everybody, warmup or not.  In a match,
// `team <name>` was a way around what `switchteam` asks for.
bool OSP_mayJoin(edict_t *ent, int team)
{
    int         invited = ent->client->resp.osp_r078;

    if (ent->client->resp.team == team) {
        gi.cprintf(ent, PRINT_HIGH, "You are already on \"%s\"!\n",
                   teams[team].netname);
        return false;
    }

    if (OSP_isLockedOut(ent, team)) {
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is locked.\n", teams[team].netname);
        return false;
    }

    if (OSP_teamCount(team) >= (int)team_maxplayers->value) {
        if (invited && invited != team + 1)
            gi.cprintf(ent, PRINT_HIGH,
                       "You have been invited to join only team %s\n",
                       teams[invited - 1].greenname);
        else
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" is full.\n",
                       teams[team].netname);
        return false;
    }

    if (sync_stat == 4 && ent->client->resp.entered == ENTERED_ENTERED &&
        (int)match_latejoin->value < 2 && invited != team + 1) {
        gi.cprintf(ent, PRINT_HIGH, "You need to be invited to switch teams.\n");
        return false;
    }
    return true;
}

// Put a client on a team. `team` == 2 means "no team yet, pick one": the mod
// then tries the client's remembered default team first (OSP_defaultTeam), and
// failing that balances by head count, breaking ties towards team 0 and never
// picking a locked team.
// gamex86.dll: 100374ED..10037A9C
// gamei386.so: 00063868..00063F8D
bool OSP_addTeamMember(edict_t *ent, int requested_team)
{
    char        tmp[164];
    edict_t     *p;
    int         t;
    int         team;

    team = requested_team;
    if (requested_team == 2) {
        if (teams[0].osp_m0f4 && teams[1].osp_m0f4) {
            if (!(ent->flags & FL_OSP_NOCMD))
                gi.cprintf(ent, PRINT_HIGH, "Sorry, both teams are locked!\n");
            else
                BotDestroy(ent);
            return false;
        }

        if (OSP_teamCount(0) >= (int)team_maxplayers->value &&
            OSP_teamCount(1) >= (int)team_maxplayers->value) {
            if (!(ent->flags & FL_OSP_NOCMD))
                gi.cprintf(ent, PRINT_HIGH, "Sorry, both teams are full!\n");
            else
                BotDestroy(ent);
            return false;
        }

        if (m_mode == 3) {
            if (OSP_1v1Team(ent))
                return true;
            return false;
        }

        if (OSP_defaultTeam(ent))
            return true;

        if ((OSP_teamCount(0) > OSP_teamCount(1) || teams[0].osp_m0f4) &&
            !teams[1].osp_m0f4)
            team = 1;
        else
            team = 0;

        // The one with room for them may be locked.
        if (OSP_teamCount(team) >= (int)team_maxplayers->value) {
            if (!(ent->flags & FL_OSP_NOCMD))
                gi.cprintf(ent, PRINT_HIGH, "\"%s\" is locked, and \"%s\" is full.\n",
                           teams[1 - team].netname, teams[team].netname);
            else
                BotDestroy(ent);
            return false;
        }
    }

    // Whoever is on the other team leaves it, with all that goes with it.  v2.75 only took
    // them off the count: a captain was not replaced, and a locked team stayed locked when
    // the last one on it had gone that way, so that nobody could get onto it any more.
    if (ent->client->resp.team != 2)
        OSP_removeTeamMember(ent, true);

    // A duellist's slot is named after them, whichever way they get into it.
    if (m_mode == 3)
        return OSP_1v1Slot(ent, team);

    ent->client->resp.team = team;
    ent->client->resp.osp_removed = false;
    ent->client->resp.osp_invited = false;
    OSP_Stats_TeamJoin(ent);

    if (!(ent->flags & FL_OSP_NOCMD)) {
        Q_snprintf(tmp, sizeof(tmp), "skin %s\n", teams[team].skin);
        gi.WriteByte(svc_stufftext);
        gi.WriteString(tmp);
        gi.unicast(ent, true);

        // team_a_name can have a space in it.
        Q_snprintf(tmp, sizeof(tmp), "set default_teamname \"%s\"\n",
                   teams[team].netname);
        Q_strlcpy(ent->osp_e3a0, teams[team].netname, sizeof(ent->osp_e3a0));
        gi.WriteByte(svc_stufftext);
        gi.WriteString(tmp);
        gi.unicast(ent, true);

        Q_snprintf(tmp, sizeof(tmp), "set default_teamskin %s\n",
                   teams[team].skin);
        Q_strlcpy(ent->osp_e3b0, teams[team].skin, sizeof(ent->osp_e3b0));
        gi.WriteByte(svc_stufftext);
        gi.WriteString(tmp);
        gi.unicast(ent, true);
    } else {
        char        userinfo[MAX_INFO_STRING];

        Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
        Info_SetValueForKey(userinfo, "skin", teams[team].skin);
        ClientUserinfoChanged(ent, userinfo);
    }

    Q_snprintf(tmp, sizeof(tmp), "%15s", teams[team].netname);
    OSP_clientConfigString(ent, CS_OSP_TEAM(team), tmp);
    Q_snprintf(tmp, sizeof(tmp), "%15s", teams[1 - team].greenname);
    OSP_clientConfigString(ent, CS_OSP_TEAM(1 - team), tmp);

    if (m_mode == 2)
        gi.bprintf(PRINT_HIGH, "%s joined team \"%s\"\n",
                   ent->client->pers.greenname, teams[team].netname);

    if (!(ent->flags & FL_OSP_BOT) && m_mode == 2) {
        // First human on the team becomes captain.
        ent->client->resp.osp_r2c4 = 1;
        for (t = 1; t <= game.maxclients; t++) {
            p = g_edicts + t;
            if (!p->inuse || !p->client ||
                p->client->resp.entered != ENTERED_ENTERED ||
                p->client->resp.team != team || p == ent ||
                (p->flags & FL_OSP_BOT))
                continue;
            if (p->client->resp.osp_r2c4) {
                ent->client->resp.osp_r2c4 = 0;
                break;
            }
        }

        if (ent->client->resp.osp_r2c4) {
            gi.cprintf(ent, PRINT_CHAT, "*** You are team captain of \"%s\". ***\n",
                       teams[team].greenname);
            if (ent->client->resp.osp_r07d[0])
                Q_strlcpy(teams[team].joincode,
                          ent->client->resp.osp_r07d,
                          sizeof(teams[team].joincode));
        }
    } else if (m_mode == 2)
        ent->client->resp.osp_r2c4 = 0;

    if (m_mode == 2 && !(ent->flags & FL_OSP_NOCMD)) {
        if (teams[team].joincode[0])
            gi.centerprintf(ent, "Team joincode is \"%s\"\n", teams[team].joincode);
        else
            gi.centerprintf(ent, "The team joincode has not been set.\n");
    }
    return true;
}

// The "I always play for <name>/<skin>" path. `defaultteam` stores a name and
// a skin on the edict; on joining this matches them against the two teams and,
// if the team it picks is still empty, renames/reskins that team to suit --
// swapping the two teams' names or skins over if the other one is in the way.
// Everybody has such a name once they have been on a team, so v2.75 let them all
// back into it when it was locked, as long as the other one was not.
//
// The team with their name is theirs, and otherwise one that is empty, as commands.txt
// says and the menu offers.  v2.75 tested for the opposite: unless a team had their name
// or their skin they went onto one with somebody on it, the first one if both had, which
// put everybody who came from another server onto the same team.
// gamex86.dll: 10037A9C..1003820B
// gamei386.so: 00063F90..000649C9
bool OSP_defaultTeam(edict_t *ent)
{
    char        msgbuf[64];
    int         team;
    int         i;
    edict_t     *p;
    int         fit;
    int         best;
    int         k;

    team = 2;
    if (!ent->osp_e3a0[0])
        return false;

    best = 0;
    for (k = 1; k >= 0; k--) {
        if (OSP_isLockedOut(ent, k))
            continue;
        fit = 0;
        if (!Q_stricmp(teams[k].netname, ent->osp_e3a0))
            fit = 4;
        else if (!OSP_teamCount(k))
            fit = 2;
        if (!Q_stricmp(teams[k].skin, ent->osp_e3b0))
            fit++;
        if (fit && fit >= best) {
            best = fit;
            team = k;
        }
    }

    if (team == 2)
        return false;

    if (!OSP_teamCount(team)) {
        if (Q_stricmp(teams[1 - team].netname, ent->osp_e3a0))
            OSP_nameTeam(team, ent->osp_e3a0);
        else if (!OSP_teamCount(1 - team)) {
            // The name we want is the OTHER team's and that team is empty, so
            // hand it our name and take theirs.
            OSP_nameTeam(1 - team, teams[team].netname);
            OSP_nameTeam(team, ent->osp_e3a0);
        }

        // "Players cannot change default teamskins": v2.75 did not ask a client for a skin
        // of its own then, and took one all the same from whoever sent it.
        if ((int)team_lockskin->value)
            ;
        else if (Q_stricmp(teams[1 - team].skin, ent->osp_e3b0))
            Q_strlcpy(teams[team].skin, ent->osp_e3b0, sizeof(teams[team].skin));
        else if (!OSP_teamCount(1 - team)) {
            Q_strlcpy(teams[1 - team].skin, teams[team].skin,
                      sizeof(teams[1 - team].skin));
            Q_strlcpy(teams[team].skin, ent->osp_e3b0, sizeof(teams[team].skin));
        }
    } else if (OSP_teamCount(team) >= (int)team_maxplayers->value)
        return false;

    ent->client->resp.team = team;
    ent->client->resp.osp_removed = false;
    ent->client->resp.osp_invited = false;
    OSP_Stats_TeamJoin(ent);

    if (!(ent->flags & FL_OSP_NOCMD)) {
        Q_snprintf(msgbuf, sizeof(msgbuf), "skin %s\n", teams[team].skin);
        gi.WriteByte(svc_stufftext);
        gi.WriteString(msgbuf);
        gi.unicast(ent, true);

        Q_snprintf(msgbuf, sizeof(msgbuf), "%15s", teams[team].netname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(team), msgbuf);
        Q_snprintf(msgbuf, sizeof(msgbuf), "%15s", teams[1 - team].greenname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(1 - team), msgbuf);
    } else {
        char        userinfo[MAX_INFO_STRING];

        Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
        Info_SetValueForKey(userinfo, "skin", teams[team].skin);
        ClientUserinfoChanged(ent, userinfo);
    }

    if (m_mode == 2)
        gi.bprintf(PRINT_HIGH, "%s joined team \"%s\"\n",
                   ent->client->pers.greenname, teams[team].netname);

    if (!(ent->flags & FL_OSP_BOT)) {
        ent->client->resp.osp_r2c4 = 1;
        {

            for (i = 1; i <= game.maxclients; i++) {
                p = g_edicts + i;
                if (!p->inuse || !p->client ||
                    p->client->resp.entered != ENTERED_ENTERED ||
                    p->client->resp.team != team || p == ent ||
                    (p->flags & FL_OSP_BOT))
                    continue;
                if (p->client->resp.osp_r2c4) {
                    ent->client->resp.osp_r2c4 = 0;
                    break;
                }
            }
        }

        if (ent->client->resp.osp_r2c4) {
            gi.cprintf(ent, PRINT_CHAT, "*** You are team captain of \"%s\". ***\n",
                       teams[team].greenname);
            if (ent->client->resp.osp_r07d[0])
                Q_strlcpy(teams[team].joincode, ent->client->resp.osp_r07d,
                          sizeof(teams[team].joincode));
        }
    } else
        ent->client->resp.osp_r2c4 = 0;

    if (m_mode == 2 && !(ent->flags & FL_OSP_NOCMD)) {
        if (teams[team].joincode[0])
            gi.centerprintf(ent, "Team joincode is \"%s\"\n", teams[team].joincode);
        else
            gi.centerprintf(ent, "The team joincode has not been set.\n");
    }
    return true;
}

// A duellist takes one of the two slots, which is called what they are.  v2.75 left a slot
// its name if the other one had theirs, which could be from the last time that they played.
// When the same two came back in the other order, or one of them moved over, each was
// announced, and logged, under the name of the other.  And `team <slot>` never changed it.
static bool OSP_1v1Slot(edict_t *ent, int team)
{
    char        nick[16];
    char        tmp[64];

    Q_strlcpy(nick, ent->client->pers.netname, sizeof(nick));
    OSP_stripStuffChars(nick);

    if (!Q_stricmp(teams[1 - team].netname, nick) && !OSP_teamCount(1 - team))
        OSP_nameTeam(1 - team, teams[team].netname);
    OSP_nameTeam(team, nick);

    ent->client->resp.team = team;
    OSP_Stats_TeamJoin(ent);

    if (!(ent->flags & FL_OSP_NOCMD)) {
        Q_snprintf(tmp, sizeof(tmp), "%15s", teams[team].netname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(team), tmp);
        Q_snprintf(tmp, sizeof(tmp), "%15s", teams[1 - team].greenname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(1 - team), tmp);
    }
    return true;
}

// 1v1 (m_mode 3): the "teams" are the two duellists, so the only choice is
// which of the two slots is free. The winner keeps their slot between rounds,
// which is why this renames the team to the player rather than the reverse.
// gamex86.dll: 1003820B..10038418
// gamei386.so: 000649CC..00064C01
bool OSP_1v1Team(edict_t *ent)
{
    int         t;
    int         team;

    team = 2;
    for (t = 1; t >= 0; t--)
        if (!OSP_teamCount(t))
            team = t;

    if (team == 2)
        return false;

    return OSP_addTeamMember(ent, team);
}

// The 1v1 waiting line: p_order[] has the client numbers, p_ordered is how many there are,
// and p_claim[] a "claim your slot by this framenum" deadline for the two players at the
// head of it, -1 once they have. A head whose deadline passes is moved to the
// back of the queue.  There is room for everybody.  In v2.75 there was for 25, and whoever
// came after them never got into the line, however short it became.
// gamex86.dll: 10038418..1003864F
// gamei386.so: 00064C04..00064EA1
bool OSP_1v1AllowJoin(edict_t *ent)
{
    int         i;
    int         until;

    OSP_1v1QueueCheck();

    if (p_ordered < 2 || !(int)team_nextuptime->value)
        return true;

    // A head has claimed their slot while they are in the game, and only then.
    // Setting -1 below is not enough to know that: a duellist who entered while
    // the line was shorter than two never got one, so their deadline ran out in
    // the middle of their duel and took them off their team, and a head whose
    // join then failed kept theirs for good. `inuse` because `entered` outlives
    // a map change, and a duellist may never finish loading the next one.
    for (i = 0; i < 2; i++) {
        edict_t *head = &g_edicts[p_order[i] + 1];

        if (head->inuse && head->client->resp.entered == ENTERED_ENTERED)
            p_claim[i] = -1;
        else if (p_claim[i] < 0)
            p_claim[i] = 0;
    }

    if (p_claim[1] > 0 && p_claim[1] < level.framenum)
        OSP_1v1Remove(&g_edicts[p_order[1] + 1], 0);
    if (p_claim[0] > 0 && p_claim[0] < level.framenum)
        OSP_1v1Remove(&g_edicts[p_order[0] + 1], 0);

    if (ent - g_edicts - 1 == p_order[0]) {
        p_claim[0] = -1;
        return true;
    }
    if (ent - g_edicts - 1 == p_order[1]) {
        p_claim[1] = -1;
        return true;
    }

    for (i = 0; i < p_ordered; i++)
        if (ent - g_edicts - 1 == p_order[i])
            break;

    gi.cprintf(ent, PRINT_CHAT, "*** It is not your turn! ***\n");
    gi.cprintf(ent, PRINT_HIGH, "%d players are ahead of you in line.\n", i);

    until = -1;
    if (!p_claim[1])
        p_claim[1] = until = level.framenum + (int)team_nextuptime->value * 10;
    else if (p_claim[1] > 0)
        until = p_claim[1];

    if (!p_claim[0])
        p_claim[0] = until = level.framenum + (int)team_nextuptime->value * 10;
    else if (p_claim[0] > 0 && p_claim[0] < until)
        until = p_claim[0];

    if (until >= 0 && i == 2)
        gi.cprintf(ent, PRINT_HIGH,
                   "Try again in %d seconds if they have not joined.\n",
                   (until - level.framenum) / 10);
    return false;
}

// Everybody who enters the level goes to the end of the line, except a duellist
// who dropped out and is back in the duel.  They have a team already, and are one
// of the two at the head of the line again.
// gamex86.dll: 1003864F..100386AC
// gamei386.so: 00064EA4..00064F41
void OSP_1v1Add(edict_t *ent)
{
    int         i;

    if (m_mode != 3 || p_ordered >= q_countof(p_order) || !(int)team_nextuptime->value ||
        ent->osp_e39c == 1)     // a referee never plays
        return;

    i = p_ordered++;
    if (i > 1 && ent->client->resp.team != 2) {
        for (; i > 1; i--)
            p_order[i] = p_order[i - 1];
        p_claim[1] = 0;        // was for whoever had moved up
    }
    p_order[i] = ent - g_edicts - 1;
    OSP_1v1QueueCheck();
}

// Take whoever has this place out of the line.  The deadlines move up with the
// players.  Left where they were, the second head's ran out on whoever took
// their place.
static void OSP_1v1Drop(int place)
{
    int         i;

    if (place == 0)
        p_claim[0] = p_claim[1];
    if (place < 2)
        p_claim[1] = 0;

    p_ordered--;
    for (i = place; i < p_ordered; i++)
        p_order[i] = p_order[i + 1];
}

// mode 1 drops the client out of the queue entirely; anything else moves them
// to the back of it. Only mode 0 also takes them off their team.
// gamex86.dll: 100386AC..100387B6
// gamei386.so: 00064F44..00065088
void OSP_1v1Remove(edict_t *ent, int mode)
{
    int         i;

    if (!(int)team_nextuptime->value)
        return;

    for (i = 0; i < p_ordered; i++) {
        if (p_order[i] == ent - g_edicts - 1) {
            OSP_1v1Drop(i);
            break;
        }
    }

    // The line is shortened above, where someone is taken out of it, and not
    // here: a client who drops while connecting was never in it, and it was the
    // last player in line who lost their place.
    if (mode != 1 && p_ordered < q_countof(p_order))
        p_order[p_ordered++] = ent - g_edicts - 1;

    if (!mode)
        ent->client->resp.team = 2;

    OSP_1v1QueueCheck();
}

// Compact the queue: drop any entry that duplicates one ahead of it, and any
// whose client has gone away.  Somebody who is still loading keeps their place,
// for half a minute if the server does not say when they give up.  v2.75 meant
// that too, but it counted from where the last level had ended, and it never
// looked at the first in line, nor at a duellist: one who had left during the
// level change came to the head of the line again and again.
// gamex86.dll: 100387B6..10038920
// gamei386.so: 00065088..000651A8
void OSP_1v1QueueCheck(void)
{
    edict_t     *queued;
    bool        drop;
    int         i;
    int         j;

    if (!(int)team_nextuptime->value)
        return;

    for (i = 0; i < p_ordered; i++) {
        queued = &g_edicts[p_order[i] + 1];
        drop = !queued->client->pers.connected ||
               (!queued->inuse &&
                queued->client->resp.osp_load_frames >= 30 * BASE_FRAMERATE);
        for (j = 0; j < i; j++)
            if (p_order[i] == p_order[j])
                drop = true;

        if (drop)
            OSP_1v1Drop(i--);
    }
}

// Take a client off their team. `quiet` suppresses both the announcement and
// the scoreboard configstring update. The captaincy passes to the first other
// human still on the team, and an emptied team is unlocked.
// gamex86.dll: 10038920..10038B29
// gamei386.so: 000651A8..000653ED
void OSP_removeTeamMember(edict_t *ent, bool quiet)
{
    char        buf[32];
    edict_t     *other;
    int         i;
    int         tno;

    tno = ent->client->resp.team;
    if (tno == 2 || ent->client->resp.entered != ENTERED_ENTERED)
        return;

    if (m_mode == 2)
        gi.bprintf(PRINT_HIGH, "%s removed from team \"%s\"\n",
                   ent->client->pers.greenname, teams[tno].netname);
    else if (!quiet)
        gi.bprintf(PRINT_HIGH,
                   "%s has become a spectator and moves to the end of the line.\n",
                   ent->client->pers.greenname);

    if (!quiet && !(ent->flags & FL_OSP_BOT)) {
        Q_snprintf(buf, sizeof(buf), "%15s", teams[tno].greenname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(tno), buf);
    }

    OSP_Stats_TeamLeave(ent);

    if (ent->client->resp.osp_r2c4) {
        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;

            if (!other->inuse || !other->client ||
                other->client->resp.entered != ENTERED_ENTERED ||
                other->client->resp.team != tno || other == ent ||
                (other->flags & FL_OSP_BOT))
                continue;

            other->client->resp.osp_r2c4 = 1;
            gi.cprintf(other, PRINT_CHAT,
                       "*** You are now team captain of \"%s\". ***\n",
                       teams[tno].greenname);
            break;
        }
    }

    ent->client->resp.osp_r2cc = tno;
    ent->client->resp.osp_invited = false;
    ent->client->resp.team = 2;
    ent->client->resp.osp_r2c4 = 0;

    if (!OSP_teamCount(tno))
        teams[tno].osp_m0f4 = 0;
}

// Rejoin the team the client was last on -- resp.osp_r2cc is where
// OSP_removeTeamMember parked it. resp.osp_r078 non-zero means the client got
// here from an invitation, which only changes which "team is full" text they
// get back.  Whoever left by themselves still belongs to it, locked or not.
// Whoever was taken off it does not, and v2.75 knew no difference.
// gamex86.dll: 10038B29..10038EA0
// gamei386.so: 000653F0..000657C0
bool OSP_readdTeamMember(edict_t *ent)
{
    char        tmp[64];
    edict_t     *p;
    int         t;
    int         team;

    team = ent->client->resp.osp_r2cc;
    if (team == 2)
        return false;

    if (ent->client->resp.osp_removed && OSP_isLockedOut(ent, team)) {
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is locked.\n", teams[team].netname);
        return false;
    }

    if (OSP_teamCount(team) >= (int)team_maxplayers->value) {
        if (ent->client->resp.osp_r078) {
            OSP_dropInvitation(ent);
            gi.cprintf(ent, PRINT_HIGH, "Sorry, the inviting team is now full!\n");
        } else
            gi.cprintf(ent, PRINT_HIGH, "Sorry, your team is now full!\n");
        return false;
    }

    ent->client->resp.team = team;
    OSP_Stats_TeamJoin(ent);        // v2.75 wrote down the team they had before
    ent->client->resp.osp_removed = false;
    ent->client->resp.osp_invited = false;

    if (!(ent->flags & FL_OSP_NOCMD)) {
        Q_snprintf(tmp, sizeof(tmp), "skin %s\n", teams[team].skin);
        gi.WriteByte(svc_stufftext);
        gi.WriteString(tmp);
        gi.unicast(ent, true);

        Q_snprintf(tmp, sizeof(tmp), "%15s", teams[team].netname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(team), tmp);
        Q_snprintf(tmp, sizeof(tmp), "%15s", teams[1 - team].greenname);
        OSP_clientConfigString(ent, CS_OSP_TEAM(1 - team), tmp);
    } else {
        char    userinfo[MAX_INFO_STRING];

        Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
        Info_SetValueForKey(userinfo, "skin", teams[team].skin);
        ClientUserinfoChanged(ent, userinfo);
    }

    gi.bprintf(PRINT_HIGH, "%s rejoined team \"%s\"\n",
               ent->client->pers.greenname, teams[team].netname);

    if (!(ent->flags & FL_OSP_BOT)) {
        ent->client->resp.osp_r2c4 = 1;
        for (t = 1; t <= game.maxclients; t++) {
            p = g_edicts + t;
            if (!p->inuse || !p->client ||
                p->client->resp.entered != ENTERED_ENTERED ||
                p->client->resp.team != team || p == ent ||
                (p->flags & FL_OSP_BOT))
                continue;
            if (p->client->resp.osp_r2c4) {
                ent->client->resp.osp_r2c4 = 0;
                break;
            }
        }

        if (ent->client->resp.osp_r2c4) {
            gi.cprintf(ent, PRINT_CHAT, "*** You are team captain of \"%s\". ***\n",
                       teams[team].greenname);
            if (ent->client->resp.osp_r07d[0])
                Q_strlcpy(teams[team].joincode, ent->client->resp.osp_r07d,
                          sizeof(teams[team].joincode));
        }
    } else
        ent->client->resp.osp_r2c4 = 0;
    return true;
}

// The two team-score status bar cells are configstrings CS_OSP_SCORE(0) and (1); a
// client sees its OWN as "(own frags) team [/fraglimit]" and the other team's
// as a bare count. The three functions below are the same formatting for one
// client, for a whole team, and for an observer.
// gamex86.dll: 10038EA0..1003904A
// gamei386.so: 000657C0..000659B8
void OSP_initTeamFrags(edict_t *ent)
{
    char        buf[32];
    char        tmp[32];
    int         teamidx;

    teamidx = ent->client->resp.team;
    if (teamidx == 2)
        return;

    if (!(ent->flags & FL_OSP_NOCMD)) {
        if (!(int)fraglimit->value) {
            Q_snprintf(tmp, sizeof(tmp), "(%i) %i", ent->client->resp.score, teams[teamidx].osp_m0f8);
            Q_snprintf(buf, sizeof(buf), "%13s", tmp);
        } else {
            Q_snprintf(tmp, sizeof(tmp), "(%i) %i/%i", ent->client->resp.score, teams[teamidx].osp_m0f8,
                    (int)fraglimit->value);
            Q_snprintf(buf, sizeof(buf), "%13s", tmp);
        }
        OSP_clientConfigString(ent, CS_OSP_SCORE(teamidx), buf);

        if (ent->client->resp.osp_r210) {
            if (!(int)fraglimit->value)
                Q_snprintf(buf, sizeof(buf), "%13i", teams[1 - teamidx].osp_m0f8);
            else {
                Q_snprintf(tmp, sizeof(tmp), "%i/%i", teams[1 - teamidx].osp_m0f8, (int)fraglimit->value);
                Q_snprintf(buf, sizeof(buf), "%13s", tmp);
            }
            OSP_clientConfigString(ent, CS_OSP_SCORE(1 - teamidx), buf);
        }
    }
}

// gamex86.dll: 1003904A..10039198
// gamei386.so: 000659B8..00065B4C
void OSP_playerTeamFrags(edict_t *ent)
{
    char        buf[32];
    char        tmp[32];
    edict_t     *other;
    int         i;
    int         teamidx;

    teamidx = ent->client->resp.team;
    if (teamidx == 2)
        return;

    for (i = 1; i <= game.maxclients; i++) {
        other = g_edicts + i;
        if (!other->inuse || !other->client || (other->flags & FL_OSP_BOT) ||
            other->client->resp.team != teamidx)
            continue;

        if (!(int)fraglimit->value) {
            Q_snprintf(tmp, sizeof(tmp), "(%i) %i", other->client->resp.score,
                    teams[teamidx].osp_m0f8);
            Q_snprintf(buf, sizeof(buf), "%13s", tmp);
        } else {
            Q_snprintf(tmp, sizeof(tmp), "(%i) %i/%i", other->client->resp.score,
                    teams[teamidx].osp_m0f8, (int)fraglimit->value);
            Q_snprintf(buf, sizeof(buf), "%13s", tmp);
        }
        OSP_clientConfigString(other, CS_OSP_SCORE(teamidx), buf);
    }
}

// gamex86.dll: 10039198..10039284
// gamei386.so: 00065B4C..00065C65
void OSP_observerTeamFrags(edict_t *ent)
{
    char        num[32];
    char        msg[32];
    int         n;

    if (sync_stat > 2 && m_mode == 2) {
        for (n = 0; n < 2; n++) {
            if (!(int)fraglimit->value)
                Q_snprintf(num, sizeof(num), "%13i", teams[n].osp_m0f8);
            else {
                Q_snprintf(msg, sizeof(msg), "%i/%i", teams[n].osp_m0f8, (int)fraglimit->value);
                Q_snprintf(num, sizeof(num), "%13s", msg);
            }
            if (!(ent->flags & FL_OSP_NOCMD))
                OSP_clientConfigString(ent, CS_OSP_SCORE(n), num);
        }
    }
}

// Push a changed team score out. teams[].osp_m110/osp_m118 cache what was last
// sent so an unchanged score costs nothing. In team mode each client is sent
// only the OTHER team's cell here (its own comes from OSP_playerTeamFrags) and
// the score also goes into the Score_A/Score_B cvars for the server browser;
// otherwise it is one broadcast configstring.
// gamex86.dll: 10039284..1003950F
// gamei386.so: 00065C68..00065F67
void OSP_updateTeamFrags(void)
{
    char        buf[80];
    char        tmp[32];
    edict_t     *other;
    int         i;
    int         j;

    for (i = 0; i < 2; i++) {
        if (sync_stat > 2) {
            if (teams[i].osp_m110 != teams[i].osp_m0f8 ||
                teams[i].osp_m118 != (int)fraglimit->value) {
                if (!(int)fraglimit->value)
                    Q_snprintf(buf, sizeof(buf), "%13i", teams[i].osp_m0f8);
                else {
                    Q_snprintf(tmp, sizeof(tmp), "%i/%i", teams[i].osp_m0f8, (int)fraglimit->value);
                    Q_snprintf(buf, sizeof(buf), "%13s", tmp);
                }

                if (m_mode == 2) {
                    for (j = 1; j <= game.maxclients; j++) {
                        other = g_edicts + j;
                        if (!other->inuse || !other->client ||
                            other->client->resp.team == i ||
                            (other->flags & FL_OSP_NOCMD))
                            continue;
                        OSP_clientConfigString(other, CS_OSP_SCORE(i), buf);
                    }

                    if (!(int)fraglimit->value)
                        Q_snprintf(buf, sizeof(buf), "%i-%s", teams[i].osp_m0f8, teams[i].netname);
                    else
                        Q_snprintf(buf, sizeof(buf), "%i/%i-%s", teams[i].osp_m0f8,
                                (int)fraglimit->value, teams[i].netname);

                    if (!i)
                        gi.cvar_set("Score_A", buf);
                    else
                        gi.cvar_set("Score_B", buf);
                } else
                    gi.configstring(CS_OSP_SCORE(i), buf);

                teams[i].osp_m110 = teams[i].osp_m0f8;
                teams[i].osp_m118 = (int)fraglimit->value;
            }
        }
    }
}

// gamex86.dll: 1003950F..10039563
// gamei386.so: 00065F68..00065FD9
void OSP_defaultteam_cmd(edict_t *ent)
{
    if (gi.argc() != 3)
        return;

    Q_strlcpy(ent->osp_e3a0, gi.argv(1), sizeof(ent->osp_e3a0));
    Q_strlcpy(ent->osp_e3b0, gi.argv(2), sizeof(ent->osp_e3b0));
    OSP_stripStuffChars(ent->osp_e3a0);
    OSP_stripStuffChars(ent->osp_e3b0);
}

// gamex86.dll: 10039563..10039598
// gamei386.so: 00065FDC..0006602E
void OSP_defaultjoincode_cmd(edict_t *ent)
{
    if (gi.argc() != 2)
        return;
    Q_strlcpy(ent->client->resp.osp_r07d, gi.argv(1), 16);
}

// `joincode` with no argument, or from a non-captain, prints the code; from a
// captain in the game it sets it; from someone not in the game it is the way
// in -- the code picks the team and hands off to OSP_teamjoin_cmd.
// gamex86.dll: 10039598..100397CE
// gamei386.so: 00066030..000662B5
void OSP_joincode_cmd(edict_t *ent)
{
    edict_t     *p;
    int         t;
    int         teamidx;

    teamidx = ent->client->resp.team;
    if (m_mode != 2 || level.intermission_framenum)
        return;

    if (ent->client->resp.entered == ENTERED_ENTERED) {
        if (!ent->client->resp.osp_r2c4 || gi.argc() == 1) {
            if (teams[teamidx].joincode[0])
                gi.cprintf(ent, PRINT_HIGH, "You're team's joincode is \"%s\"\n",
                           teams[teamidx].joincode);
            else
                gi.cprintf(ent, PRINT_HIGH, "No joincode set for your team.\n");
            return;
        }

        Q_strlcpy(teams[teamidx].joincode, gi.argv(1),
                  sizeof(teams[teamidx].joincode));
        for (t = 1; t <= game.maxclients; t++) {
            p = g_edicts + t;
            if (!p->inuse || !p->client ||
                p->client->resp.team != teamidx)
                continue;

            gi.centerprintf(p, "Team joincode is now \"%s\".\n",
                            gi.argv(1));
        }
        return;
    }

    if (gi.argc() == 1 || !gi.argv(1)) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: joincode <team_joincode_string>\n");
        return;
    }

    if (teams[0].joincode[0] && !Q_stricmp(gi.argv(1), teams[0].joincode)) {
        ent->client->resp.osp_r078 = 1;
        OSP_teamjoin_cmd(ent, teams[0].netname);
    } else if (teams[1].joincode[0] && !Q_stricmp(gi.argv(1), teams[1].joincode)) {
        ent->client->resp.osp_r078 = 2;
        OSP_teamjoin_cmd(ent, teams[1].netname);
    } else
        gi.cprintf(ent, PRINT_HIGH, "Illegal joincode.\n");
}

// `teamname <words>` -- warmup only. The argument is squeezed to at most 15
// non-space characters before it is accepted, so "Red Team" becomes "RedTeam".
// gamex86.dll: 100397CE..10039BE4
// gamei386.so: 000662B8..0006670F
void OSP_teamname_cmd(edict_t *ent)
{
    char        buf[128];
    char        pname[64];
    char        cmd[64];
    edict_t     *player;
    int         i;
    int         j;
    int         tnum;

    tnum = ent->client->resp.team;
    if (tnum == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Current teamname: \"%s\"\n",
                   teams[tnum].netname);
        return;
    }

    if (sync_stat > 2) {
        gi.cprintf(ent, PRINT_HIGH, "Cannot change team's name during match!\n");
        return;
    }

    Q_strlcpy(buf, gi.args(), 31);

    for (i = 0, j = 0; i < strlen(buf) && j < 15; i++) {
        /* strip spaces/control chars (original) and, additionally, the console
           command separators, quote and macro char so a team name cannot inject
           commands into teammates via the "set default_teamname" stufftext. */
        if ((unsigned char)buf[i] <= ' ' || (unsigned char)buf[i] == 0x7f ||
            buf[i] == ';' || buf[i] == '"' || buf[i] == '$' || buf[i] == '\\')
            continue;
        pname[j++] = buf[i];
    }
    pname[j] = 0;

    if (!pname[0]) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, a team needs a name.\n");
        return;
    }

    if (!Q_stricmp(pname, teams[1 - tnum].netname)) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot use same name for both teams.\n");
        return;
    }

    gi.bprintf(PRINT_HIGH, "Team \"%s\" renamed to \"%s\"\n",
               teams[tnum].netname, pname);
    OSP_nameTeam(tnum, pname);
    Q_snprintf(cmd, sizeof(cmd), "set default_teamname \"%s\"\n", pname);

    for (i = 1; i <= game.maxclients; i++) {
        player = g_edicts + i;
        if (!player->inuse || !player->client || (player->flags & FL_OSP_NOCMD))
            continue;
        if (player->client->resp.team == tnum) {
            Q_snprintf(buf, sizeof(buf), "%15s", teams[tnum].netname);
            OSP_clientConfigString(player, CS_OSP_TEAM(tnum), buf);
            gi.WriteByte(svc_stufftext);
            gi.WriteString(cmd);
            gi.unicast(player, true);
        }
    }

    if (m_mode == 2) {
        gi.cvar_set("Score_A", "WARMUP");
        gi.cvar_set("Score_B", "WARMUP");
    }
    OSP_setShowParams();
}

// `teamskin <skin>` -- warmup only, and only when the server has not set
// team_lockskin.  Two faults faithfully reproduced from the real image: the
// bot arm rewrites the CALLER's userinfo rather than the client it is looping
// over, and the skin it installs is indexed by the CLIENT loop counter
// (`teams[i]`) rather than by `team`, which walks off the end of teams[] for
// every client past the second.
// gamex86.dll: 10039BE4..10039E6B
// gamei386.so: 00066710..00066A3F
void OSP_teamskin_cmd(edict_t *ent)
{
    char        stuff[320];
    char        skin[MAX_QPATH];
    edict_t     *p;
    int         t;
    int         teamidx;

    teamidx = ent->client->resp.team;
    if (ent->client->resp.team == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Current teamskin: \"%s\"\n", teams[teamidx].skin);
        return;
    }

    if ((int)team_lockskin->value) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, teamskins are locked by server.\n");
        return;
    }

    if (sync_stat > 0) {
        gi.cprintf(ent, PRINT_HIGH, "Cannot change team's skin after warmup!\n");
        return;
    }

    // What it comes down to is what is compared, and announced.  "male/grunt;" was not
    // the same as the other team's "male/grunt".
    Q_strlcpy(skin, gi.argv(1), sizeof(skin));
    OSP_stripStuffChars(skin);
    if (!skin[0]) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, a team needs a skin.\n");
        return;
    }

    if (!Q_stricmp(skin, teams[1 - teamidx].skin)) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot use same skin for both teams.\n");
        return;
    }

    gi.bprintf(PRINT_HIGH, "Team %s skin changed to \"%s\"\n",
               teams[teamidx].greenname, skin);
    Q_strlcpy(teams[teamidx].skin, skin, sizeof(teams[teamidx].skin));
    Q_snprintf(stuff, sizeof(stuff), "skin %s; set default_teamskin %s\n",
               teams[teamidx].skin, teams[teamidx].skin);

    for (t = 1; t <= game.maxclients; t++) {
        p = g_edicts + t;
        if (!p->inuse || !p->client ||
            p->client->resp.team != teamidx)
            continue;

        {
            if (p->flags & FL_OSP_NOCMD) {
                char    userinfo[MAX_INFO_STRING];

                Q_strlcpy(userinfo, p->client->pers.userinfo, sizeof(userinfo));
                Info_SetValueForKey(userinfo, "skin", teams[teamidx].skin);
                ClientUserinfoChanged(p, userinfo);
            } else {
                gi.WriteByte(svc_stufftext);
                gi.WriteString(stuff);
                gi.unicast(p, true);
            }
        }
    }
    OSP_setShowParams();
}

// `team [<name>]`. `name` non-NULL is the OSP_joincode_cmd entry, which has
// already picked the team; otherwise the name comes from the command line.
// resp.osp_r078 is the pending invitation: 1 or 2 meaning "invited to team
// 0 or 1", and it is what lets a player past that team being locked.
// gamex86.dll: 10039E6B..1003A309
// gamei386.so: 00066A40..00066FB4
void OSP_teamjoin_cmd(edict_t *ent, char *name)
{
    char        teamname[32];
    int         i;

    // `team` alone only asks which one they are on.
    if (gi.argc() == 1) {
        if (ent->client->resp.team == 2) {
            gi.cprintf(ent, PRINT_HIGH, "You aren't currently on any team.\n");
            return;
        }
        gi.cprintf(ent, PRINT_HIGH, "You are on team \"%s\"\n",
                   teams[ent->client->resp.team].netname);
        return;
    }

    if (OSP_refuseReferee(ent))
        return;

    if (m_mode == 3 && ent->client->resp.entered != ENTERED_ENTERED) {
        if (!OSP_1v1AllowJoin(ent))
            return;
    }

    if (name)
        Q_strlcpy(teamname, name, sizeof(teamname));
    else
        Q_strlcpy(teamname, OSP_args(), 16);

    if (who_paused == -2) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot join on a forced pause.\n");
        return;
    }

    if (OSP_refuseLatecomer(ent))
        return;

    for (i = 0; i < 2; i++) {
        if (!Q_stricmp(teamname, teams[i].netname)) {
            if (!OSP_mayJoin(ent, i))
                return;

            ent->client->resp.osp_r078 = 0;
            if (ent->client->resp.team != 2) {
                ent->client->pers.score = 0;
                ent->client->resp.osp_r0a0 = 0;
            }
            ent->client->resp.osp_r20c = 0;
            OSP_addTeamMember(ent, i);

            if (sync_stat < 4 && ent->client->resp.entered == ENTERED_ENTERED &&
                !(ent->flags & FL_OSP_BOT))
                OSP_notready_cmd(ent, true);

            if (ent->client->resp.entered != ENTERED_ENTERED) {
                active_clients++;
                ent->client->chase_target = NULL;
                ent->client->resp.entered = ENTERED_ENTERED;
                ent->client->resp.osp_r240 = 0;
                ent->client->osp_t040 = 0;
                ent->client->osp_t03c = NULL;
                if (!ent->client->resp.osp_r030) {
                    ent->client->resp.osp_r030 = 1;
                    ent->client->resp.enterframe = level.framenum;
                } else
                    ent->client->resp.enterframe =
                        level.framenum - ent->client->resp.osp_r2d4;
                ent->client->resp.score = ent->client->resp.osp_r248;
                ent->client->resp.osp_r0a0--;
                ent->client->resp.osp_r09c--;
                // like every other way into the game; in 1v1 v2.75 told nobody
                gi.bprintf(PRINT_HIGH, "%s entered the game (clients = %i)\n",
                           ent->client->pers.netname, active_clients);
                EntityListAdd(ent);
                OSP_Stats_PlayerEnter(ent);
            }

            if (sync_stat > 2)
                OSP_initTeamFrags(ent);
            OSP_setShowParams();
            return;
        }
    }

    gi.cprintf(ent, PRINT_HIGH, "Unknown team \"%s\"\n", teamname);
}

// gamex86.dll: 1003A309..1003A4EC
// gamei386.so: 00066FB4..000671F9
void OSP_switchteam_cmd(edict_t *ent)
{
    int         team;

    team = ent->client->resp.team;
    if (team == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    if (who_paused == -2) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, cannot switch teams during a forced pause.\n");
        return;
    }

    if (OSP_teamCount(1 - team) < (int)team_maxplayers->value) {
        // v2.75 refuses in warmup and says the other team is full, which it
        // is not -- the head count above just proved otherwise.  Only the
        // wording is corrected here: whether "switchteam" ought to work in
        // warmup at all is the mod's own call, and "team <name>" does the
        // same thing there.
        if (sync_stat < 4) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Use \"team %s\" to change teams during warmup.\n",
                       teams[1 - team].netname);
            return;
        }

        if (OSP_isLockedOut(ent, 1 - team)) {
            gi.cprintf(ent, PRINT_HIGH, "Sorry, \"%s\" is locked.\n",
                       teams[1 - team].netname);
            return;
        }

        if (ent->client->resp.osp_r078 != (1 - team) + 1 &&
            (int)match_latejoin->value < 2) {
            gi.cprintf(ent, PRINT_HIGH,
                       "You need to be invited to switch teams.\n");
            return;
        }

        // v2.75 took the captaincy away again from whoever had just been told that they had
        // it, and the team they came to had no captain.  It also left them invited: when they
        // had switched back, nobody could invite them any more.
        OSP_removeTeamMember(ent, false);
        ent->client->resp.osp_r2cc = 1 - team;
        OSP_readdTeamMember(ent);
        ent->client->resp.osp_r078 = 0;
        ent->client->resp.osp_r20c = 0;
        ent->client->pers.score = 0;

        if (sync_stat < 4)
            OSP_notready_cmd(ent, true);
        OSP_initTeamFrags(ent);
        OSP_setShowParams();
        return;
    }

    gi.cprintf(ent, PRINT_HIGH, "Sorry, the other team is full.\n");
}

// `invite <player>` -- a captain's way past a locked or full team. The
// invitation is stored on the TARGET as resp.osp_r078 = team + 1 (so that 0
// still means "no invitation") plus resp.osp_r2cc as the team to re-add to.
// gamex86.dll: 1003A4EC..1003A71B
// gamei386.so: 000671FC..0006748F
void OSP_teaminvite_cmd(edict_t *ent)
{
    edict_t     *target;

    if (ent->client->resp.entered != ENTERED_ENTERED) {
        gi.cprintf(ent, PRINT_HIGH, "You must be in the game to invite others!\n");
        return;
    }
    if (ent->client->resp.team == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You must be on a team to invite others!\n");
        return;
    }
    if (!ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH, "Only captains can invite others!\n");
        return;
    }
    if (gi.argc() == 1) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: invite <player_name>\n");
        return;
    }

    target = OSP_findPlayer(OSP_args());
    if (!target) {
        gi.cprintf(ent, PRINT_HIGH, "Player \"%s\" is not logged on.\n", OSP_args());
        return;
    }
    if (target == ent) {
        gi.cprintf(ent, PRINT_HIGH, "You can't invite youself!\n");
        return;
    }
    if (target->client->resp.team == ent->client->resp.team) {
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is already on your team!\n",
                   target->client->pers.netname);
        return;
    }

    {
        if (OSP_teamCount(ent->client->resp.team) >=
            (int)team_maxplayers->value) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Sorry, your team is already full (max %d players).\n",
                       (int)team_maxplayers->value);
            return;
        }
        if (target->client->resp.osp_r078) {
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" has already been invited.\n",
                       target->client->pers.netname);
            return;
        }

        target->client->resp.osp_invited = true;
        target->client->resp.osp_before_r030 = target->client->resp.osp_r030;
        target->client->resp.osp_before_r2cc = target->client->resp.osp_r2cc;

        target->client->resp.osp_r030 = 1;
        target->client->resp.osp_r078 = ent->client->resp.team + 1;
        target->client->resp.osp_r2cc = ent->client->resp.team;

        gi.cprintf(target, PRINT_HIGH, "You have been invited to join team %s\n",
                   teams[ent->client->resp.team].greenname);
        gi.cprintf(ent, PRINT_HIGH, "%s has been sent a \"join\" invitation.\n",
                   target->client->pers.greenname);
        OSP_inviteMenu(target);
    }
}

// Nothing comes of an invitation: they have declined it, or the team is full.
// `observe` takes somebody who has been in the game before back to the team they
// were last on, locked or not, and an invitation is made to look like that.  v2.75
// left it so, and whoever had said no could still get onto the locked team.  Once
// they have joined or left a team the two are their own.
void OSP_dropInvitation(edict_t *ent)
{
    client_respawn_t    *resp = &ent->client->resp;

    resp->osp_r078 = 0;
    if (resp->osp_invited) {
        resp->osp_invited = false;
        resp->osp_r030 = resp->osp_before_r030;
        resp->osp_r2cc = resp->osp_before_r2cc;
    }
}

// lock/unlock/readyteam/notreadyteam share one shape: a captain acts on their
// own team, a referee names the team on the command line.
// gamex86.dll: 1003A71B..1003A856
// gamei386.so: 00067490..000675EA
void OSP_lockteam_cmd(edict_t *ent)
{
    int         team;

    team = ent->client->resp.team;

    if (!ent->osp_e39c && !ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Only captains or referees can lock a team.\n");
        return;
    }

    if (ent->osp_e39c) {
        if (ent->client->resp.entered != ENTERED_ENTERED && gi.argc() == 1) {
            gi.cprintf(ent, PRINT_HIGH, "Ref: Usage: lockteam <teamname>\n");
            return;
        }

        if (gi.argc() > 1) {
            if (!Q_stricmp(OSP_args(), teams[0].netname))
                team = 0;
            else if (!Q_stricmp(OSP_args(), teams[1].netname))
                team = 1;
            else {
                gi.cprintf(ent, PRINT_HIGH,
                           "Ref (lockteam): unknown team \"%s\"\n", OSP_args());
                return;
            }
        }
    }

    if (team == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    teams[team].osp_m0f4 = 1;
    gi.cprintf(ent, PRINT_HIGH,
               "Team locked.  Use \"invite\" to allow others to join.\n");
}

// gamex86.dll: 1003A856..1003A991
// gamei386.so: 000675EC..00067746
void OSP_unlockteam_cmd(edict_t *ent)
{
    int         team;

    team = ent->client->resp.team;

    if (!ent->osp_e39c && !ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Only captains or referees can unlock a team.\n");
        return;
    }

    if (ent->osp_e39c) {
        if (ent->client->resp.entered != ENTERED_ENTERED && gi.argc() == 1) {
            gi.cprintf(ent, PRINT_HIGH, "Ref: Usage: unlockteam <teamname>\n");
            return;
        }

        if (gi.argc() > 1) {
            if (!Q_stricmp(OSP_args(), teams[0].netname))
                team = 0;
            else if (!Q_stricmp(OSP_args(), teams[1].netname))
                team = 1;
            else {
                gi.cprintf(ent, PRINT_HIGH,
                           "Ref (unlockteam): unknown team \"%s\"\n", OSP_args());
                return;
            }
        }
    }

    if (team == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    teams[team].osp_m0f4 = 0;
    gi.cprintf(ent, PRINT_HIGH, "Team unlocked.  Anybody can now join.\n");
}

// gamex86.dll: 1003A991..1003AB8C
// gamei386.so: 00067748..00067962
void OSP_readyteam_cmd(edict_t *ent)
{
    edict_t     *p;
    int         t;
    int         teamidx;

    teamidx = ent->client->resp.team;
    // The second disjunct re-tests osp_e39c, which the first has already
    // settled -- another of the target's duplicate-condition bugs.
    if (!ent->osp_e39c ||
        (ent->osp_e39c && !ent->client->resp.osp_r2c4 &&
         ent->client->resp.entered == ENTERED_ENTERED && gi.argc() == 1)) {
        if (teamidx == 2) {
            gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
            return;
        }
        if (!ent->client->resp.osp_r2c4 && !ent->osp_e39c) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Only team captain can \"ready\" entire team.\n");
            return;
        }
    } else {
        if (gi.argc() == 1) {
            gi.cprintf(ent, PRINT_HIGH, "Ref: Usage: readyteam <teamname>\n");
            return;
        }
        if (!Q_stricmp(OSP_args(), teams[0].netname))
            teamidx = 0;
        else if (!Q_stricmp(OSP_args(), teams[1].netname))
            teamidx = 1;
        else {
            gi.cprintf(ent, PRINT_HIGH,
                       "Ref (readyteam): unknown team \"%s\"\n", OSP_args());
            return;
        }
    }

    if (sync_stat >= 4)
        return;

    for (t = 1; t <= game.maxclients; t++) {
        p = g_edicts + t;
        if (!p->inuse || !p->client ||
            p->client->resp.team != teamidx ||
            p->client->resp.entered != ENTERED_ENTERED ||
            p->client->resp.osp_r20c)
            continue;

        OSP_ready_cmd(p, true);
        if (sync_stat)
            break;
    }

    gi.bprintf(PRINT_HIGH, "Team \"%s\" is ready!\n", teams[teamidx].greenname);
}

// gamex86.dll: 1003AB8C..1003AD79
// gamei386.so: 00067964..00067B73
void OSP_notreadyteam_cmd(edict_t *ent)
{
    edict_t     *p;
    int         t;
    int         teamidx;

    teamidx = ent->client->resp.team;
    // The second disjunct re-tests osp_e39c, which the first has already
    // settled -- another of the target's duplicate-condition bugs.
    if (!ent->osp_e39c ||
        (ent->osp_e39c && !ent->client->resp.osp_r2c4 &&
         ent->client->resp.entered == ENTERED_ENTERED && gi.argc() == 1)) {
        if (teamidx == 2) {
            gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
            return;
        }
        if (!ent->client->resp.osp_r2c4 && !ent->osp_e39c) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Only team captain can \"notready\" entire team.\n");
            return;
        }
    } else {
        if (gi.argc() == 1) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Ref (notreadyteam): Usage: notreadyteam <teamname>\n");
            return;
        }
        if (!Q_stricmp(OSP_args(), teams[0].netname))
            teamidx = 0;
        else if (!Q_stricmp(OSP_args(), teams[1].netname))
            teamidx = 1;
        else {
            gi.cprintf(ent, PRINT_HIGH, "Ref: unknown team \"%s\"\n", OSP_args());
            return;
        }
    }

    if (sync_stat >= 4)
        return;

    for (t = 1; t <= game.maxclients; t++) {
        p = g_edicts + t;
        if (!p->inuse || !p->client ||
            p->client->resp.team != teamidx ||
            p->client->resp.entered != ENTERED_ENTERED ||
            !p->client->resp.osp_r20c)
            continue;

        OSP_notready_cmd(p, true);
    }

    gi.bprintf(PRINT_HIGH, "Team \"%s\" is NOT ready!\n", teams[teamidx].greenname);
}

// A bot gives no orders, and nobody else could be captain while one was.
static bool OSP_refuseBotCaptain(edict_t *ent, edict_t *bot)
{
    if (!(bot->flags & FL_OSP_BOT))
        return false;

    gi.cprintf(ent, PRINT_HIGH, "\"%s\" is a bot, and cannot be team captain.\n",
               bot->client->pers.netname);
    return true;
}

// `captain` with no argument reports the captain; a captain naming a player
// hands the job over; a referee names a team, and with two arguments names a
// team and a player. resp.osp_r2c4 is the captain flag throughout.
// gamex86.dll: 1003AD79..1003B2FC
// gamei386.so: 00067B74..00068120
void OSP_captain_cmd(edict_t *ent)
{
    edict_t     *other;
    int         i;
    int         prevcap;
    int         tnum;

    tnum = ent->client->resp.team;
    if (ent->osp_e39c) {
        if (ent->client->resp.entered != ENTERED_ENTERED && gi.argc() == 1) {
            gi.cprintf(ent, PRINT_HIGH, "Ref: Usage: captain <teamname>\n");
            return;
        }
        if (gi.argc() > 1 && !ent->client->resp.osp_r2c4) {
            if (!Q_stricmp(gi.argv(1), teams[0].netname))
                tnum = 0;
            else if (!Q_stricmp(gi.argv(1), teams[1].netname))
                tnum = 1;
            else {
                gi.cprintf(ent, PRINT_HIGH,
                           "Ref (captain): unknown team \"%s\"\n", gi.argv(1));
                return;
            }
        }
    }

    if (tnum == 2) {
        gi.cprintf(ent, PRINT_HIGH, "You have not joined any team yet.\n");
        return;
    }

    // Nobody is asking to change anything -- just report.
    if ((!ent->client->resp.osp_r2c4 && !ent->osp_e39c) || gi.argc() == 1 ||
        (!ent->client->resp.osp_r2c4 && ent->osp_e39c && gi.argc() == 2)) {
        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;
            if (!other->inuse || !other->client ||
                other->client->resp.team != tnum ||
                other->client->resp.entered != ENTERED_ENTERED ||
                !other->client->resp.osp_r2c4)
                continue;

            gi.cprintf(ent, PRINT_HIGH, "Current team captain is \"%s\"\n",
                       other->client->pers.netname);
            return;
        }
        gi.cprintf(ent, PRINT_HIGH, "Currently, there is no team captain.\n");
        return;
    }

    // A captain handing the job over names the new captain in OSP_args().
    if (ent->client->resp.osp_r2c4 && gi.argc() > 1) {
        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;
            if (!other->inuse || !other->client ||
                other->client->resp.team != tnum ||
                other->client->resp.entered != ENTERED_ENTERED ||
                Q_stricmp(OSP_args(), other->client->pers.netname))
                continue;

            if (OSP_refuseBotCaptain(ent, other))
                return;

            gi.cprintf(ent, PRINT_HIGH, "Team captain is now \"%s\"\n",
                       other->client->pers.netname);
            gi.cprintf(other, PRINT_HIGH, "You are now team captain.\n");
            ent->client->resp.osp_r2c4 = 0;
            other->client->resp.osp_r2c4 = 1;
            return;
        }
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not on team %s.\n",
                   OSP_args(), teams[tnum].netname);
        return;
    }

    // Referee form: `captain <tnum> <player>`.
    if (ent->osp_e39c && gi.argc() > 2) {
        prevcap = -1;
        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;
            if (!other->inuse || !other->client ||
                other->client->resp.team != tnum ||
                other->client->resp.entered != ENTERED_ENTERED ||
                !other->client->resp.osp_r2c4)
                continue;

            prevcap = i;
            break;
        }

        if (prevcap < 0)
            gi.cprintf(ent, PRINT_HIGH, "There is no team captain for \"%s\".\n",
                       teams[tnum].netname);

        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;
            if (!other->inuse || !other->client ||
                other->client->resp.team != tnum ||
                other->client->resp.entered != ENTERED_ENTERED ||
                Q_stricmp(gi.argv(2), other->client->pers.netname))
                continue;

            if (OSP_refuseBotCaptain(ent, other))
                return;

            gi.cprintf(ent, PRINT_HIGH, "Team captain is now \"%s\"\n",
                       other->client->pers.netname);
            gi.cprintf(other, PRINT_HIGH, "You are now team captain.\n");
            other->client->resp.osp_r2c4 = 1;
            if (prevcap >= 0 && prevcap != i) {
                g_edicts[prevcap].client->resp.osp_r2c4 = 0;
                gi.cprintf(g_edicts + prevcap, PRINT_HIGH, "Team captain is now \"%s\"\n",
                           other->client->pers.netname);
            }
            return;
        }

        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not on team %s.\n",
                   gi.argv(2), teams[tnum].netname);
    } else
        gi.cprintf(ent, PRINT_HIGH, "Unknown captain request (%d)\n", gi.argc());
}

// gamex86.dll: 1003B2FC..1003B3AB
// gamei386.so: 00068120..000681C9
void OSP_captains_cmd(edict_t *ent)
{
    edict_t     *other;
    int         i;

    for (i = 1; i <= game.maxclients; i++) {
        other = g_edicts + i;
        if (!other->inuse || !other->client ||
            other->client->resp.entered != ENTERED_ENTERED ||
            !other->client->resp.osp_r2c4)
            continue;

        gi.cprintf(ent, PRINT_HIGH, "Team captain for %s is \"%s\".\n",
                   teams[other->client->resp.team].netname,
                   other->client->pers.netname);
    }
}

// A captain (or a referee, who must name the team first) drops a player from
// the team. A bot is destroyed outright through the Gladiator SDK's `removebot`
// server command; a human is dropped into observer mode, and does not get back
// while the team is locked unless they are invited again or know the joincode.
// gamex86.dll: 1003B3AB..1003B6BC
// gamei386.so: 000681CC..000684DE
void OSP_kickplayer_cmd(edict_t *ent)
{
    char        pname[32];
    edict_t     *victim;
    int         i;
    int         tnum;

    tnum = ent->client->resp.team;
    if (!ent->osp_e39c && !ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH, "Only team captains can kick players.\n");
        return;
    }

    if (ent->client->resp.osp_r2c4 && gi.argc() < 2) {
        gi.cprintf(ent, PRINT_HIGH, "Usage: kickplayer <player_name>\n");
        return;
    }

    if (ent->osp_e39c && gi.argc() < 3 && !ent->client->resp.osp_r2c4) {
        gi.cprintf(ent, PRINT_HIGH,
                   "(Referee) Usage: kickplayer <team_name> <player_name>\n");
        return;
    }

    if (ent->client->resp.osp_r2c4)
        Q_strlcpy(pname, OSP_args(), sizeof(pname));
    else {
        if (!Q_stricmp(gi.argv(1), teams[0].netname))
            tnum = 0;
        else if (!Q_stricmp(gi.argv(1), teams[1].netname))
            tnum = 1;
        else {
            gi.cprintf(ent, PRINT_HIGH,
                       "Ref (kickplayer): unknown team \"%s\"\n", gi.argv(1));
            return;
        }
        Q_strlcpy(pname, gi.argv(2), sizeof(pname));
    }

    victim = OSP_findPlayer(pname);
    if (!victim) {
        for (i = 1; i <= game.maxclients; i++) {
            victim = g_edicts + i;
            if (!victim->inuse || !victim->client ||
                victim->client->resp.team != tnum ||
                victim->client->resp.entered != ENTERED_ENTERED ||
                Q_stricmp(pname, victim->client->pers.netname))
                continue;
            break;
        }
        if (i > game.maxclients) {
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not on team %s\n",
                       pname, teams[tnum].greenname);
            return;
        }
    } else if (victim->client->resp.team != tnum ||
               victim->client->resp.entered != ENTERED_ENTERED) {
        gi.cprintf(ent, PRINT_HIGH, "\"%s\" is not on team %s\n",
                   pname, teams[tnum].greenname);
        return;
    }

    // To take oneself off the team is to `observe`, and no way around its rules.
    if (victim == ent) {
        OSP_startObserve(ent);
        return;
    }

    // By name, whichever way they were found: that is all removebot knows.
    gi.bprintf(PRINT_HIGH, "%s has been removed from \"%s\"\n",
               victim->client->pers.netname, teams[tnum].netname);

    if (victim->flags & FL_OSP_NOCMD) {
        OSP_removeBots(1, victim->client->pers.netname);
    } else {
        OSP_makeObserver(victim);
        victim->client->resp.osp_removed = true;
        if (victim->client->resp.osp_r078 == tnum + 1)
            victim->client->resp.osp_r078 = 0;
    }
}

// `queue` -- print the 1v1 waiting line. The two slots at the head of it also
// get their claim deadline seeded here if it has not been set yet, which is
// why a read-only-looking command writes p_claim[].
// gamex86.dll: 1003B6BC..1003B926
// gamei386.so: 000684E0..000687D4
void OSP_1v1queue_cmd(edict_t *ent)
{
    char        tmp[128];
    char        scratch[64];
    int         t;

    if (!(int)team_nextuptime->value) {
        gi.cprintf(ent, PRINT_HIGH, "Player queueing currently disabled.\n");
        return;
    }

    OSP_1v1QueueCheck();

    gi.cprintf(ent, PRINT_HIGH, "\nCurrent 1v1 queue:\n------------------\n");

    for (t = 0; t < p_ordered; t++) {
        edict_t *queued = &g_edicts[p_order[t] + 1];

        if (!queued->client)
            continue;

        if (p_order[t] == ent - g_edicts - 1)
            Q_strlcpy(tmp, ent->client->pers.greenname, sizeof(tmp));
        else
            Q_strlcpy(tmp, queued->client->pers.netname, sizeof(tmp));

        if (t < 2) {
            // who is still loading has `entered` from the last level
            if (queued->inuse && queued->client->resp.entered == ENTERED_ENTERED)
                Q_strlcat(tmp, " [Playing]", sizeof(tmp));
            else {
                if (!p_claim[t])
                    p_claim[t] =
                        level.framenum + (int)team_nextuptime->value * 10;

                if (p_claim[t] > 0) {
                    if (p_claim[t] < level.framenum)
                        Q_strlcat(tmp, " [Not yet joined --> will give up slot]", sizeof(tmp));
                    else {
                        if (!queued->inuse)
                            Q_snprintf(scratch, sizeof(scratch),
                                    " [Connecting --> must join in %d sec]",
                                    (p_claim[t] - level.framenum) / 10);
                        else
                            Q_snprintf(scratch, sizeof(scratch),
                                       " [Not yet joined --> must join in %d sec]",
                                       (p_claim[t] - level.framenum) / 10);
                        Q_strlcat(tmp, scratch, sizeof(tmp));
                    }
                } else
                    Q_strlcat(tmp, " [Not yet joined]", sizeof(tmp));
            }
        }

        gi.cprintf(ent, PRINT_HIGH, "%d. %s\n", t + 1, tmp);
    }

    gi.cprintf(ent, PRINT_HIGH, "\n");
}

// Wipe both teams back to the server's configured names. The green copy is
// rebuilt from the plain one by the same `+= 0x80` loop OSP_defaultTeam uses.
// gamex86.dll: 1003B926..1003BAF5
// gamei386.so: 000687D4..000689BE
void OSP_teamReset(void)
{
    int         i;

    for (i = 0; i < 2; i++) {
        teams[i].osp_m0f8 = 0;
        teams[i].osp_m0f4 = 0;
        teams[i].osp_m0f0 = 0;
        teams[i].osp_m100 = 0;
        teams[i].osp_m0fc = 0;
        teams[i].osp_m104 = 0;
        teams[i].osp_m108 = 0;
        teams[i].joincode[0] = 0;
        teams[i].osp_m124 = 0;
    }

    Q_strlcpy(teams[0].netname, team_a_name->string, 16);
    Q_strlcpy(teams[0].greenname, team_a_name->string, 16);
    for (i = 0; i < strlen(teams[0].greenname); i++)
        teams[0].greenname[i] += 128;

    Q_strlcpy(teams[1].netname, team_b_name->string, 16);
    Q_strlcpy(teams[1].greenname, team_b_name->string, 16);
    for (i = 0; i < strlen(teams[1].greenname); i++)
        teams[1].greenname[i] += 128;

    if (m_mode == 2) {
        gi.cvar_set("Score_A", "WARMUP");
        gi.cvar_set("Score_B", "WARMUP");
    }
}

// End of match: announce the result, stamp teams[].osp_m124 with 1 = won,
// 2 = lost, 4 = tied, and print the two-line team summary. In 1v1 the loser
// goes to the back of the queue instead.
// gamex86.dll: 1003BAF5..1003BFAB
// gamei386.so: 000689C0..00068DF4
void OSP_findTeamWinner(void)
{
    edict_t     *ent;
    int         winpct;
    int         loserpct;
    int         order[2];   // [0] = winning team, [1] = losing team

    order[0] = 0;
    order[1] = 1;
    if (teams[0].osp_m0f8 < teams[1].osp_m0f8) {
        order[0] = 1;
        order[1] = 0;
    }

    if (teams[order[0]].osp_m0f8 < 1)
        winpct = 0;
    else if (!teams[order[0]].osp_m0fc ||
             !(teams[order[0]].osp_m0fc + teams[order[0]].osp_m0f8))
        winpct = 100;
    else
        winpct = teams[order[0]].osp_m0f8 * 100 /
                 (teams[order[0]].osp_m0f8 + teams[order[0]].osp_m0fc);

    if (teams[order[1]].osp_m0f8 < 1)
        loserpct = 0;
    else if (!teams[order[1]].osp_m0fc ||
             !(teams[order[1]].osp_m0fc + teams[order[1]].osp_m0f8))
        loserpct = 100;
    else
        loserpct = teams[order[1]].osp_m0f8 * 100 /
                   (teams[order[1]].osp_m0f8 + teams[order[1]].osp_m0fc);

    if (teams[order[0]].osp_m0f8 > teams[order[1]].osp_m0f8) {
        teams[order[0]].osp_m124 = 1;
        teams[order[1]].osp_m124 = 2;
        gi.bprintf(PRINT_HIGH, "\n\n%s defeats %s: %d - %d\n\n",
                   teams[order[0]].netname, teams[order[1]].netname,
                   teams[order[0]].osp_m0f8, teams[order[1]].osp_m0f8);
    } else {
        teams[order[0]].osp_m124 = 4;
        teams[order[1]].osp_m124 = 4;
        gi.bprintf(PRINT_HIGH, "\n\nTied match! (%d to %d)\n\n",
                   teams[order[0]].osp_m0f8, teams[order[1]].osp_m0f8);
    }

    if (m_mode == 2) {
        gi.bprintf(PRINT_HIGH, "Frt: Fratricides          F  S  E\n");
        gi.bprintf(PRINT_HIGH, "EK : Enemy Kills       E  r  u  f\n");
        gi.bprintf(PRINT_HIGH, " S : Score         S   K  t  i  f\n");
        gi.bprintf(PRINT_HIGH, "====================================\n");
        gi.bprintf(PRINT_HIGH, "%-16s %3d %3d %2d %2d %d%%\n",
                   teams[order[0]].netname, teams[order[0]].osp_m0f8,
                   teams[order[0]].osp_m100, teams[order[0]].osp_m104,
                   teams[order[0]].osp_m108, winpct);
        gi.bprintf(PRINT_HIGH, "%-16s %3d %3d %2d %2d %d%%\n\n",
                   teams[order[1]].netname, teams[order[1]].osp_m0f8,
                   teams[order[1]].osp_m100, teams[order[1]].osp_m104,
                   teams[order[1]].osp_m108, loserpct);
        return;
    }

    gi.bprintf(PRINT_HIGH, "Sui: Suicides            S  E\n");
    gi.bprintf(PRINT_HIGH, " EK: Enemy Kills      E  u  f\n");
    gi.bprintf(PRINT_HIGH, "  S: Score        S   K  i  f\n");
    gi.bprintf(PRINT_HIGH, "================================\n");
    gi.bprintf(PRINT_HIGH, "%-15s %3d %3d %2d %d%%\n",
               teams[order[0]].netname, teams[order[0]].osp_m0f8,
               teams[order[0]].osp_m100, teams[order[0]].osp_m108, winpct);
    gi.bprintf(PRINT_HIGH, "%-15s %3d %3d %2d %d%%\n\n",
               teams[order[1]].netname, teams[order[1]].osp_m0f8,
               teams[order[1]].osp_m100, teams[order[1]].osp_m108, loserpct);

    for (winpct = 1; winpct <= game.maxclients; winpct++) {
        ent = g_edicts + winpct;
        if (!ent->inuse || !ent->client)
            continue;

        if (ent->client->resp.team == order[1] &&
            ent->client->resp.entered == ENTERED_ENTERED) {
            OSP_1v1Remove(ent, 2);
            return;
        }
    }
}

// A tied match: mode 1 is sudden death straight away, mode 2 always adds time,
// anything else adds time until `count` reaches team_overtime_count and then
// falls back to sudden death. `frag_offset` is what makes the next frag win.  In v2.75
// it was the teams' score plus one, less one for every suicide, and nobody reads more out
// of it than whether it is 0.  It was that for a tie at -1: both teams had one suicide
// more than they had frags, and sudden death was announced anew in every frame.
// gamex86.dll: 1003BFAB..1003C185
// gamei386.so: 00068DF4..0006910B
bool OSP_overtimeWork(int count)
{
    if (!(int)team_overtime_mode->value)
        return false;

    if ((int)team_overtime_mode->value == 1) {
        frag_offset = 1;
        gi.bprintf(PRINT_HIGH, "Tied match!! Sudden Death mode in effect!!!\n");
        return true;
    }

    if ((int)team_overtime_mode->value == 2) {
        overtime_timer += (int)team_overtime_time->value;
        gi.bprintf(PRINT_HIGH, "Tied match!! %d minutes added to time!\n",
                   (int)team_overtime_time->value);

        if ((int)team_overtime_time->value >= 1)
            start_count = 3;
        if ((int)team_overtime_time->value >= 5)
            start_count = 1;
        if ((int)team_overtime_time->value >= 10)
            start_count = 0;

        return true;
    }

    if (count >= (int)team_overtime_count->value) {
        frag_offset = 1;
        gi.bprintf(PRINT_HIGH, "Tied match!! Sudden Death mode now in effect!!!\n");
        return true;
    }

    overtime_timer += (int)team_overtime_time->value;
    gi.bprintf(PRINT_HIGH, "Tied match!! %d minutes added to time!\n",
               (int)team_overtime_time->value);

    if ((int)team_overtime_time->value >= 1)
        start_count = 3;
    if ((int)team_overtime_time->value >= 5)
        start_count = 1;
    if ((int)team_overtime_time->value >= 10)
        start_count = 0;

    return true;
}

//=============================================================================
//
// The three scoreboard renderers and the team-chat command.  Same object as the
// team code above: real pads this object's .rodata to 4 at its start (the float
// constants below give it that alignment) and not at the join, and real's DLL
// starts OSP_showTeamScores at an unaligned 1003C185 with no int3.  Being in
// one TU is also what lets -O3 inline OSP_teamCount into the scoreboards, the
// loop real's ELF has inline and real's DLL calls.
//
// Four named functions plus four file-statics that have no symbol and whose
// names here are therefore <INVENTED>: sayteam_location (id CTF's
// CTFSay_Team_Location), sayteam_armor (CTF's CTFSay_Team_Armor),
// sayteam_sight (the mod's own, %n) and loc_findradius (CTF's, unchanged).
//
// OSP_sayteam_cmd is id CTF's CTFSay_Team with the %-expansion table rebuilt:
// CTF's l/a/h/t/w survive, the mod adds %n, and %t -- CTF's tech report --
// now reports RUNES instead.  %r and %t are two separate case bodies with
// identical contents.

static edict_t *loc_findradius(edict_t *from, vec3_t org, float rad);

// The team scoreboard, small-roster variant.  With more than six players in
// the game it hands straight over to OSP_showBIGTeamScores, which is the same
// board without the efficiency column.
//
// Each team gets a `client 80` banner card, a column header and up to FOUR
// rows; row 3 is a "...and you" promotion that swaps the viewer in when he is
// on that team and ranked below the visible four, exactly as OSP_showScores
// does at row 9.  The two teams' sorted lists live in one pair of 2-D arrays
// and are built here rather than by OSP_DoRankSort, but with the same three
// keys: score descending, then deaths and suicides ascending.
// gamex86.dll: 1003C185..1003D40E
// gamei386.so: 0006910C..0006A3A6
void OSP_showTeamScores(edict_t *ent)
{
    int         rank[2][256];
    int         pscore[2][256];
    int         viewers[256];
    char        rowline[200];
    char        str[256];
    char        temp[1024];
    char        buf[1400];
    char        time[32];
    int         tarr[2];
    int         count[2];
    int         i;
    int         eff;
    int         nframes;
    int         m;
    int         y;
    int         sideno;
    int         kk;
    int         basey;
    int         cscore;
    int         obscount;
    int         size;
    gclient_t   *cl;
    edict_t     *player;

    y = 0;
    obscount = 0;
    size = 0;

    if (active_clients > 6) {
        OSP_showBIGTeamScores(ent);
        return;
    }

    tarr[0] = 0;
    tarr[1] = 1;

    for (sideno = 0; sideno < 2; sideno++) {
        count[sideno] = 0;

        for (i = 0; i <= game.maxclients; i++) {
            player = g_edicts + 1 + i;

            if (!player->inuse || !player->client)
                continue;

            // observers are collected once, on the first team's pass
            if (!sideno && player->client->resp.entered != ENTERED_ENTERED) {
                viewers[obscount] = i;
                obscount++;
                continue;
            }

            if (player->client->resp.team != tarr[sideno])
                continue;

            cscore = game.clients[i].resp.score;

            for (kk = 0; kk < count[sideno]; kk++) {
                if (cscore > pscore[sideno][kk])
                    break;
                if (cscore == pscore[sideno][kk]) {
                    if (game.clients[i].resp.osp_r014 < game.clients[rank[sideno][kk]].resp.osp_r014)
                        break;
                    if (game.clients[i].resp.osp_r014 == game.clients[rank[sideno][kk]].resp.osp_r014 &&
                        game.clients[i].resp.osp_r2c0 < game.clients[rank[sideno][kk]].resp.osp_r2c0)
                        break;
                }
            }

            for (m = count[sideno]; m > kk; m--) {
                rank[sideno][m] = rank[sideno][m - 1];
                pscore[sideno][m] = pscore[sideno][m - 1];
            }

            rank[sideno][kk] = i;
            pscore[sideno][kk] = cscore;
            count[sideno]++;
        }

        for (i = 0; i < count[sideno]; i++) {
            player = g_edicts + 1 + rank[sideno][i];
            player->client->resp.osp_r208 = i + 1;
        }
    }

    buf[0] = 0;

    if (level.intermission_framenum != 0)
        ent->client->ps.stats[27] = CS_OSP_ENDINFO;
    else
        ent->client->ps.stats[27] = CS_OSP_VERSION;

    size = strlen(buf);
    basey = 0;

    for (sideno = 0; sideno < 2; sideno++) {
        if (count[sideno] > 4)
            count[sideno] = 4;

        for (i = 0; i < count[sideno]; i++) {
            cl = game.clients + rank[sideno][i];
            player = g_edicts + 1 + rank[sideno][i];
            y = basey + i * 8;

            if (i == 3 && ent->client->resp.team == sideno &&
                ent->client->resp.osp_r208 > 4) {
                player = ent;
                cl = ent->client;
                y += 2;
                i = cl->resp.osp_r208 - 1;
            }

            if (cl->resp.enterframe < sync_frame)
                nframes = level.framenum - sync_frame + 1;
            else
                nframes = level.framenum - cl->resp.enterframe + 1;

            if (nframes < 1)
                nframes = 1;

            if (cl->resp.score < 1)
                eff = 0;
            else if (!cl->resp.osp_r014 ||
                     !(cl->resp.osp_r014 + cl->resp.score))
                eff = 100;
            else
                eff = cl->resp.score * 100 /
                      (cl->resp.score + cl->resp.osp_r014);

            // The team card is emitted once, above the first rowline.
            if (!i) {
                Q_snprintf(rowline, sizeof(rowline), "%i", teams[tarr[sideno]].osp_m0f8);
                for (m = 0; m < strlen(rowline); m++)
                    rowline[m] += 128;

                if (level.intermission_framenum == 0 || sideno) {
                    Q_snprintf(temp, sizeof(temp),
                               "client 80 %i %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                               "yv %i string2 \"Score: %s\"yv %i string2 \"Blunders: %i\""
                               "yv %i string2 \"# Players: %i\"",
                               basey - 16, rank[sideno][i], 0, 0, 0,
                               teams[tarr[sideno]].netname, basey - 8, rowline,
                               basey, teams[tarr[sideno]].osp_m104 + teams[tarr[sideno]].osp_m108,
                               basey + 8, OSP_teamCount(tarr[sideno]));

                    y += 26;
                    basey += 26;
                } else {
                    OSP_getDateInfo(time);

                    if (manual_map == 1)
                        Q_snprintf(str, sizeof(str), "[ Voted map change ]");
                    else if (manual_map == 2)
                        Q_snprintf(str, sizeof(str), "[ Voted server config change ]");
                    else if (teams[0].osp_m124 == 1)
                        Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                                teams[0].greenname, teams[1].greenname,
                                teams[0].osp_m0f8, teams[1].osp_m0f8);
                    else if (teams[1].osp_m124 == 1)
                        Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                                teams[1].greenname, teams[0].greenname,
                                teams[1].osp_m0f8, teams[0].osp_m0f8);
                    else
                        Q_snprintf(str, sizeof(str), "[ Tied match! (%d to %d) ]",
                                teams[1].osp_m0f8, teams[0].osp_m0f8);

                    Q_snprintf(temp, sizeof(temp),
                               "client 80 %i %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                               "yv %i string2 \"Score: %s\"yv %i string2 \"Blunders: %i\""
                               "yv %i string2 \"# Players: %i\""
                               "xv 0 yv -43 cstring2 \"%s\"yv -25 cstring2 \"%s\"",
                               basey - 16, rank[sideno][i], 0, 0, 0,
                               teams[tarr[sideno]].netname, basey - 8, rowline,
                               basey, teams[tarr[sideno]].osp_m104 + teams[tarr[sideno]].osp_m108,
                               basey + 8, OSP_teamCount(tarr[sideno]), str, time);

                    y += 26;
                    basey += 26;
                }

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;
                memcpy(buf + size, temp, kk + 1);
                size += kk;

                if (level.intermission_framenum != 0 && sync_stat > 2)
                    Q_snprintf(temp, sizeof(temp),
                               "xv 120 yv %i string \"Frg Dth Frt Su Eff%% Ping\"xv -16 ",
                               y);
                else if (sync_stat == 4)
                    Q_snprintf(temp, sizeof(temp),
                               "xv 24 yv %i string \"Player          Frags Deaths Ping\"xv 8 ",
                               y);
                else
                    Q_snprintf(temp, sizeof(temp),
                               "xv 8 yv %i string \"Player          MATCH_STATUS Time Ping\"xv 8 ",
                               y);

                y += 8;
                basey += 8;
                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;
                memcpy(buf + size, temp, kk + 1);
                size += kk;
            }

            if (sync_stat > 2) {
                if (level.intermission_framenum != 0)
                    Q_snprintf(rowline, sizeof(rowline), "%-16s%4i%4i%4i%3i%4i%%%5i",
                            cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, cl->resp.osp_r028,
                            cl->resp.osp_r2c0, eff, cl->ping);
                else
                    Q_snprintf(rowline, sizeof(rowline), "%i %-16s%4i   %3i   %4i", i + 1,
                            cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, cl->ping);

                if (player != ent)
                    Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
                else
                    Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);
            } else if (cl->resp.osp_r20c) {
                Q_snprintf(rowline, sizeof(rowline), "%-16s*** READY ***%3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);
            } else {
                Q_snprintf(rowline, sizeof(rowline), "%-16s [NOT READY] %3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
            }

            kk = strlen(temp);
            if (size + kk >= sizeof(buf))
                break;

            memcpy(buf + size, temp, kk + 1);
            size += kk;
        }

        if (OSP_teamCount(tarr[sideno]) > 1 && level.intermission_framenum != 0) {
            if (OSP_teamCount(0) + OSP_teamCount(1) < 8 &&
                sync_stat > 2) {
                y += 11;

                if (teams[tarr[sideno]].osp_m0f8 < 1)
                    eff = 0;
                else if (teams[tarr[sideno]].osp_m0fc == 0 ||
                         teams[tarr[sideno]].osp_m0fc + teams[tarr[sideno]].osp_m0f8 == 0)
                    eff = 100;
                else
                    eff = teams[tarr[sideno]].osp_m0f8 * 100 /
                          (teams[tarr[sideno]].osp_m0f8 + teams[tarr[sideno]].osp_m0fc);

                Q_snprintf(rowline, sizeof(rowline), " *** TOTALS:    %4i %3i  %2i %2i %3i%%",
                        teams[tarr[sideno]].osp_m0f8, teams[tarr[sideno]].osp_m0fc,
                        teams[tarr[sideno]].osp_m104, teams[tarr[sideno]].osp_m108, eff);
                Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;

                memcpy(buf + size, temp, kk + 1);
                size += kk;
            }
        }

        basey = y + 40;
    }

    if (active_clients < 8) {
        y += 24;

        for (i = 0; i < obscount; i++) {
            player = g_edicts + 1 + viewers[i];

            if (!i) {
                Q_snprintf(temp, sizeof(temp),
                           "xv 32 yv %i string2 \"Observers:\"xv 40 ", y);

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;

                memcpy(buf + size, temp, kk + 1);
                size += kk;
                y += 12;
            }

            if (player->osp_e39c)
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"[Ref]%s (p:%d)\"", y,
                           player->client->pers.netname, player->client->ping);
            else
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s (p:%d)\"", y,
                           player->client->pers.netname, player->client->ping);

            kk = strlen(temp);
            if (size + kk >= sizeof(buf))
                break;

            memcpy(buf + size, temp, kk + 1);
            size += kk;
            y += 8;
        }
    }

    gi.WriteByte(svc_layout);
    gi.WriteString(buf);

    if (level.intermission_framenum != 0 &&
        ent->client->resp.entered == ENTERED_ENTERED)
        Q_strlcpy(old_scores, buf, sizeof(old_scores));
}

// The team scoreboard, large-roster variant -- reached ONLY from
// OSP_showTeamScores' opening `if (active_clients > 6)`.  Same board, three
// differences: the team card is a text line instead of the `client 80`
// picture, the efficiency column is gone from the header and the row, and
// TOTALS loses its trailing percentage.  With the bigger roster it also shows
// SIX rows per team rather than four, and the "...and you" promotion moves to
// row 5 with a rank threshold of 6.
// gamex86.dll: 1003D40E..1003E45F
// gamei386.so: 0006A3A8..0006B3B6
void OSP_showBIGTeamScores(edict_t *ent)
{
    int         rank[2][256];
    int         pscore[2][256];
    int         viewers[256];
    char        rowline[512];
    char        str[256];
    char        temp[1024];
    char        buf[1400];
    char        time[32];
    int         tarr[2];
    int         count[2];
    int         i;
    int         nframes;
    int         m;
    int         y;
    int         sideno;
    int         kk;
    int         basey;
    int         cscore; /* invented: insertion-sort score snapshot */
    int         obscount;
    int         size;
    gclient_t   *cl;
    edict_t     *player;

    y = 0;
    obscount = 0;
    size = 0;

    tarr[0] = 0;
    tarr[1] = 1;

    for (sideno = 0; sideno < 2; sideno++) {
        count[sideno] = 0;

        for (i = 0; i <= game.maxclients; i++) {
            player = g_edicts + 1 + i;

            if (!player->inuse || !player->client)
                continue;

            // observers are collected once, on the first team's pass
            if (!sideno && player->client->resp.entered != ENTERED_ENTERED) {
                viewers[obscount] = i;
                obscount++;
                continue;
            }

            if (player->client->resp.team != tarr[sideno])
                continue;

            cscore = game.clients[i].resp.score;

            for (kk = 0; kk < count[sideno]; kk++) {
                if (cscore > pscore[sideno][kk])
                    break;
                if (cscore == pscore[sideno][kk]) {
                    if (game.clients[i].resp.osp_r014 < game.clients[rank[sideno][kk]].resp.osp_r014)
                        break;
                    if (game.clients[i].resp.osp_r014 == game.clients[rank[sideno][kk]].resp.osp_r014 &&
                        game.clients[i].resp.osp_r2c0 < game.clients[rank[sideno][kk]].resp.osp_r2c0)
                        break;
                }
            }

            for (m = count[sideno]; m > kk; m--) {
                rank[sideno][m] = rank[sideno][m - 1];
                pscore[sideno][m] = pscore[sideno][m - 1];
            }

            rank[sideno][kk] = i;
            pscore[sideno][kk] = cscore;
            count[sideno]++;
        }

        for (i = 0; i < count[sideno]; i++) {
            player = g_edicts + 1 + rank[sideno][i];
            player->client->resp.osp_r208 = i + 1;
        }
    }

    buf[0] = 0;

    if (level.intermission_framenum != 0)
        ent->client->ps.stats[27] = CS_OSP_ENDINFO;
    else
        ent->client->ps.stats[27] = CS_OSP_VERSION;

    size = strlen(buf);
    basey = 0;

    for (sideno = 0; sideno < 2; sideno++) {
        if (count[sideno] > 6)
            count[sideno] = 6;

        for (i = 0; i < count[sideno]; i++) {
            cl = game.clients + rank[sideno][i];
            player = g_edicts + 1 + rank[sideno][i];
            y = basey + i * 8;

            if (i == 5 && ent->client->resp.team == sideno &&
                ent->client->resp.osp_r208 > 6) {
                player = ent;
                cl = ent->client;
                y += 2;
                i = cl->resp.osp_r208 - 1;
            }

            if (cl->resp.enterframe < sync_frame)
                nframes = level.framenum - sync_frame + 1;
            else
                nframes = level.framenum - cl->resp.enterframe + 1;

            if (nframes < 1)
                nframes = 1;

            // The team card is emitted once, above the first rowline.
            if (!i) {
                Q_snprintf(rowline, sizeof(rowline), "%i", teams[tarr[sideno]].osp_m0f8);
                for (m = 0; m < strlen(rowline); m++)
                    rowline[m] += 128;

                // The target passes the three y positions as basey-16, basey-8,
                // and basey, respectively.
                if (level.intermission_framenum == 0 || sideno) {
                    Q_snprintf(temp, sizeof(temp),
                               "xv 78 yv %i string \"%s\"yv %i string2 \"Score: %s\""
                               "yv %i string2 \"Skin: %s\"",
                               basey - 16, teams[tarr[sideno]].netname, basey - 8, rowline,
                               basey, teams[tarr[sideno]].skin);

                    y += 18;
                    basey += 18;
                } else {
                    OSP_getDateInfo(time);

                    if (manual_map == 1)
                        Q_snprintf(str, sizeof(str), "[ Voted map change ]");
                    else if (manual_map == 2)
                        Q_snprintf(str, sizeof(str), "[ Voted server config change ]");
                    else if (teams[0].osp_m124 == 1)
                        Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                                teams[0].greenname, teams[1].greenname,
                                teams[0].osp_m0f8, teams[1].osp_m0f8);
                    else if (teams[1].osp_m124 == 1)
                        Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                                teams[1].greenname, teams[0].greenname,
                                teams[1].osp_m0f8, teams[0].osp_m0f8);
                    else
                        Q_snprintf(str, sizeof(str), "[ Tied match! (%d to %d) ]",
                                teams[1].osp_m0f8, teams[0].osp_m0f8);

                    Q_snprintf(temp, sizeof(temp),
                               "xv 78 yv %i string \"%s\"yv %i string2 \"Score: %s\""
                               "yv %i string2 \"Skin: %s\""
                               "xv 0 yv -43 cstring2 \"%s\"yv -33 cstring2 \"%s\"",
                               basey - 16, teams[tarr[sideno]].netname, basey - 8, rowline,
                               basey, teams[tarr[sideno]].skin, str, time);

                    y += 18;
                    basey += 18;
                }

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;
                memcpy(buf + size, temp, kk + 1);
                size += kk;

                if (level.intermission_framenum != 0 && sync_stat > 2)
                    Q_snprintf(temp, sizeof(temp),
                               "xv 140 yv %i string \"Frg Dth Frt Su Ping\"xv 4 ",
                               y);
                else if (sync_stat == 4)
                    Q_snprintf(temp, sizeof(temp),
                               "xv 24 yv %i string \"Player          Frags Deaths Ping\"xv 8 ",
                               y);
                else
                    Q_snprintf(temp, sizeof(temp),
                               "xv 8 yv %i string \"Player          MATCH_STATUS Time Ping\"xv 8 ",
                               y);

                y += 8;
                basey += 8;

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;
                memcpy(buf + size, temp, kk + 1);
                size += kk;
            }

            if (sync_stat > 2) {
                if (level.intermission_framenum != 0)
                    Q_snprintf(rowline, sizeof(rowline), "%-16s%4i%4i%4i%3i%5i",
                            cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, cl->resp.osp_r028,
                            cl->resp.osp_r2c0, cl->ping);
                else
                    Q_snprintf(rowline, sizeof(rowline), "%i %-16s%4i   %3i   %4i", i + 1,
                            cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, cl->ping);

                if (player != ent)
                    Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
                else
                    Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);
            } else if (cl->resp.osp_r20c) {
                Q_snprintf(rowline, sizeof(rowline), "%-16s*** READY ***%3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);
            } else {
                Q_snprintf(rowline, sizeof(rowline), "%-16s [NOT READY] %3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
            }

            kk = strlen(temp);
            if (size + kk >= sizeof(buf))
                break;

            memcpy(buf + size, temp, kk + 1);
            size += kk;
        }

        if (OSP_teamCount(tarr[sideno]) > 1 && level.intermission_framenum != 0) {
            if (OSP_teamCount(0) + OSP_teamCount(1) < 12 &&
                sync_stat > 2) {
                y += 11;

                Q_snprintf(rowline, sizeof(rowline), " *** TOTALS:    %4i %3i  %2i %2i",
                        teams[tarr[sideno]].osp_m0f8, teams[tarr[sideno]].osp_m0fc,
                        teams[tarr[sideno]].osp_m104, teams[tarr[sideno]].osp_m108);
                Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;

                memcpy(buf + size, temp, kk + 1);
                size += kk;
            }
        }

        basey = y + 40;
    }

    if (active_clients < 12) {
        y += 24;

        for (i = 0; i < obscount; i++) {
            player = g_edicts + 1 + viewers[i];

            if (!i) {
                Q_snprintf(temp, sizeof(temp),
                           "xv 32 yv %i string2 \"Observers:\"xv 40 ", y);

                kk = strlen(temp);
                if (size + kk >= sizeof(buf))
                    break;

                memcpy(buf + size, temp, kk + 1);
                size += kk;
                y += 12;
            }

            if (player->osp_e39c)
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"[Ref]%s (p:%d)\"", y,
                           player->client->pers.netname, player->client->ping);
            else
                Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s (p:%d)\"", y,
                           player->client->pers.netname, player->client->ping);

            kk = strlen(temp);
            if (size + kk >= sizeof(buf))
                break;

            memcpy(buf + size, temp, kk + 1);
            size += kk;
            y += 8;
        }
    }

    gi.WriteByte(svc_layout);
    gi.WriteString(buf);

    if (level.intermission_framenum != 0 &&
        ent->client->resp.entered == ENTERED_ENTERED)
        Q_strlcpy(old_scores, buf, sizeof(old_scores));
}

// The 1v1 scoreboard.  Unlike the deathmatch board this one is two player
// CARDS, not a table: each of the two team slots gets its own "client 80"
// banner with the player's icon, frag total and suicide count, then its own
// column header and its own single row, 48 units apart.  Observers are listed
// underneath.  Only the row strcpy is length-guarded; the banner and header
// go on unconditionally.
// gamex86.dll: 1003E45F..1003EF69
// gamei386.so: 0006B3B8..0006BDC1
void OSP_show1v1Scores(edict_t *ent)
{
    int         viewers[256];
    char        rowline[512];
    char        str[256];
    char        temp[1024];
    char        buf[1400];
    char        time[32];
    int         cids[2];
    int         tarr[2];
    int         i;
    int         eff;
    int         nframes;
    int         y;
    int         sideno;
    int         kk;
    int         basey;
    int         obscount;
    int         size;
    gclient_t   *cl;
    edict_t     *player;

    y = 0;
    obscount = 0;
    size = 0;
    tarr[0] = 0;
    tarr[1] = 1;
    cids[0] = -1;
    cids[1] = -1;

    for (i = 0; i < game.maxclients; i++) {
        player = g_edicts + i + 1;

        if (!player->inuse || !player->client)
            continue;

        if (player->client->resp.entered != ENTERED_ENTERED) {
            viewers[obscount] = i;
            obscount++;
            continue;
        }

        if (!player->client->resp.team)
            cids[0] = i;
        else if (player->client->resp.team == 1)
            cids[1] = i;
    }

    buf[0] = 0;

    if (level.intermission_framenum != 0)
        ent->client->ps.stats[27] = CS_OSP_ENDINFO;
    else
        ent->client->ps.stats[27] = CS_OSP_VERSION;

    size = strlen(buf);
    basey = 0;

    for (sideno = 0; sideno < 2; sideno++) {
        // An empty seat skips its card; the other one is still drawn.
        if (cids[sideno] == -1)
            continue;

        cl = game.clients + cids[sideno];
        // Computed and never read again within the loop -- dead, but
        // faithfully reproduced.
        player = g_edicts + 1 + cids[sideno];
        y = basey;

        if (cl->resp.enterframe < sync_frame)
            nframes = level.framenum - sync_frame + 1;
        else
            nframes = level.framenum - cl->resp.enterframe + 1;

        if (nframes < 1)
            nframes = 1;

        if (cl->resp.score < 1)
            eff = 0;
        else if (!cl->resp.osp_r014 ||
                 !(cl->resp.osp_r014 + cl->resp.score))
            eff = 100;
        else
            eff = cl->resp.score * 100 /
                  (cl->resp.score + cl->resp.osp_r014);

        // the team's frag total, in green
        Q_snprintf(rowline, sizeof(rowline), "%i", teams[tarr[sideno]].osp_m0f8);
        for (kk = 0; kk < strlen(rowline); kk++)
            rowline[kk] += 128;

        // Only the first card at intermission carries the result line and
        // the time; everything else uses the short banner.
        if (level.intermission_framenum == 0 || sideno)
            Q_snprintf(temp, sizeof(temp),
                       "client 80 %i %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                       "yv %i string2 \"Frags: %s\"yv %i string2 \"Suicides: %i\"",
                       basey - 16, cids[sideno], 0, 0, 0, teams[tarr[sideno]].netname,
                       basey - 4, rowline, basey + 4, teams[tarr[sideno]].osp_m108);
        else {
            OSP_getDateInfo(time);

            if (manual_map == 1)
                Q_snprintf(str, sizeof(str), "[ Voted map change ]");
            else if (manual_map == 2)
                Q_snprintf(str, sizeof(str), "[ Voted server config change ]");
            else if (teams[0].osp_m124 == 1)
                Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                        teams[0].greenname, teams[1].greenname,
                        teams[0].osp_m0f8, teams[1].osp_m0f8);
            else if (teams[1].osp_m124 == 1)
                Q_snprintf(str, sizeof(str), "[ %s defeats %s: %d to %d ]",
                        teams[1].greenname, teams[0].greenname,
                        teams[1].osp_m0f8, teams[0].osp_m0f8);
            else
                Q_snprintf(str, sizeof(str), "[ Tied match! (%d to %d) ]",
                        teams[1].osp_m0f8, teams[0].osp_m0f8);

            Q_snprintf(temp, sizeof(temp),
                       "client 80 %i %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                       "yv %i string2 \"Frags: %s\"yv %i string2 \"Suicides: %i\""
                       "xv 0 yv -43 cstring2 \"%s\"yv -25 cstring2 \"%s\"",
                       basey - 16, cids[sideno], 0, 0, 0, teams[tarr[sideno]].netname,
                       basey - 4, rowline, basey + 4, teams[tarr[sideno]].osp_m108, str, time);
        }

        // Real advances BOTH accumulators at each step, even though `basey` is
        // dead from here until it is reassigned `y + 48` below.
        y += 26;
        basey += 26;
        kk = strlen(temp);
        if (size + kk >= sizeof(buf))
            break;
        memcpy(buf + size, temp, kk + 1);
        size += kk;

        if (level.intermission_framenum != 0 && sync_stat > 2)
            Q_snprintf(temp, sizeof(temp),
                       "xv -8 yv %i string \"Player          Frags Deaths Eff%% FPH Ping\"xv -8 ",
                       y);
        else if (sync_stat == 4)
            Q_snprintf(temp, sizeof(temp),
                       "xv 0 yv %i string \"Player          Frags Deaths Ping\"xv 0 ",
                       y);
        else
            Q_snprintf(temp, sizeof(temp),
                       "xv 8 yv %i string \"Player          Frags Deaths Time Ping\"xv 8 ",
                       y);

        y += 8;
        basey += 8;
        kk = strlen(temp);
        if (size + kk >= sizeof(buf))
            break;
        memcpy(buf + size, temp, kk + 1);
        size += kk;

        if (sync_stat > 2) {
            if (level.intermission_framenum != 0)
                Q_snprintf(rowline, sizeof(rowline), "%-16s%4i%6i%6i%%%4i%5i", cl->pers.netname,
                        cl->resp.score, cl->resp.osp_r014, eff,
                        cl->resp.score * 36000 / nframes, cl->ping);
            else
                Q_snprintf(rowline, sizeof(rowline), "%-16s%4i   %3i   %4i", cl->pers.netname,
                        cl->resp.score, cl->resp.osp_r014, cl->ping);

            Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
        } else if (cl->resp.osp_r20c) {
            Q_snprintf(rowline, sizeof(rowline), "%-16s*** READY ***%3i  %4i", cl->pers.netname,
                    nframes / 600, cl->ping);
            Q_snprintf(temp, sizeof(temp), "yv %i string \"%s\"", y, rowline);
        } else {
            Q_snprintf(rowline, sizeof(rowline), "%-16s [NOT READY] %3i  %4i", cl->pers.netname,
                    nframes / 600, cl->ping);
            Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s\"", y, rowline);
        }

        kk = strlen(temp);
        if (size + kk >= sizeof(buf))
            break;

        memcpy(buf + size, temp, kk + 1);
        size += kk;
        basey = y + 48;
    }

    y += 24;

    for (i = 0; i < obscount; i++) {
        player = g_edicts + 1 + viewers[i];

        if (!i) {
            Q_snprintf(temp, sizeof(temp),
                       "xv 32 yv %i string2 \"Observers:\"xv 40 ", y);

            kk = strlen(temp);
            if (size + kk >= sizeof(buf))
                break;

            memcpy(buf + size, temp, kk + 1);
            size += kk;
            y += 12;
        }

        Q_snprintf(temp, sizeof(temp), "yv %i string2 \"%s (p:%d)\"", y,
                   player->client->pers.netname, player->client->ping);

        kk = strlen(temp);
        if (size + kk >= sizeof(buf))
            break;

        memcpy(buf + size, temp, kk + 1);
        size += kk;
        y += 8;
    }

    gi.WriteByte(svc_layout);
    gi.WriteString(buf);

    if (level.intermission_framenum != 0 &&
        ent->client->resp.entered == ENTERED_ENTERED)
        Q_strlcpy(old_scores, buf, sizeof(old_scores));
}

// id CTF's 23-entry table, a NAMED global here rather than CTF's file-static.
// Two changes from CTF's: the two `item_flag_team*` rows are gone (this mod
// has no flags to stand near) and every priority is therefore one lower.
loc_t   loc_names[23] = {
    {   "item_quad",                1   },
    {   "item_invulnerability",     1   },
    {   "weapon_bfg",               2   },
    {   "weapon_railgun",           3   },
    {   "weapon_rocketlauncher",    3   },
    {   "weapon_hyperblaster",      3   },
    {   "weapon_chaingun",          3   },
    {   "weapon_grenadelauncher",   3   },
    {   "weapon_machinegun",        3   },
    {   "weapon_supershotgun",      3   },
    {   "weapon_shotgun",           3   },
    {   "item_power_screen",        4   },
    {   "item_power_shield",        4   },
    {   "item_armor_body",          5   },
    {   "item_armor_combat",        5   },
    {   "item_armor_jacket",        5   },
    {   "item_silencer",            6   },
    {   "item_breather",            6   },
    {   "item_enviro",              6   },
    {   "item_adrenaline",          6   },
    {   "item_bandolier",           7   },
    {   "item_pack",                7   },
    {   NULL,                       0   }
};

// %l -- name the nearest landmark.  CTF's CTFSay_Team_Location with the
// capture-the-flag half removed, so there is no "the red " / "the blue ".
// gamex86.dll: 1003F349..1003F6B9
// gamei386.so: 0006BDC1..0006C0C7
// Every sayteam_* helper writes into OSP_sayteam_cmd's `scratch`.
#define OSP_SAYTEAM_BUF 1024

static void sayteam_location(edict_t *who, char *buf)
{
    edict_t     *what = NULL;
    edict_t     *hot = NULL;
    float       hotdist = 999999, newdist;
    vec3_t      v;
    int         hotindex = 999;
    int         i;
    const gitem_t   *item;
    bool    hotsee = false;
    bool    cansee;

    while ((what = loc_findradius(what, who->s.origin, 1024)) != NULL) {
        for (i = 0; loc_names[i].classname; i++)
            if (strcmp(what->classname, loc_names[i].classname) == 0)
                break;
        if (!loc_names[i].classname)
            continue;

        // something we can see gets priority over something we can't
        cansee = loc_CanSee(what, who);
        if (cansee && !hotsee) {
            hotsee = true;
            hotindex = loc_names[i].priority;
            hot = what;
            VectorSubtract(what->s.origin, who->s.origin, v);
            hotdist = VectorLength(v);
            continue;
        }

        if (hotsee && !cansee)
            continue;
        if (hotsee && hotindex < loc_names[i].priority)
            continue;

        VectorSubtract(what->s.origin, who->s.origin, v);
        newdist = VectorLength(v);

        if (newdist < hotdist ||
            (cansee && loc_names[i].priority < hotindex)) {
            hot = what;
            hotdist = newdist;
            hotindex = loc_names[i].priority;
            hotsee = loc_CanSee(hot, who);
        }
    }

    if (!hot) {
        Q_strlcpy(buf, "nowhere", OSP_SAYTEAM_BUF);
        return;
    }

    what = NULL;
    while ((what = G_Find(what, FOFS(classname), hot->classname)) != NULL) {
        if (what == hot)
            continue;
        break;
    }

    if ((item = FindItemByClassname(hot->classname)) == NULL) {
        Q_strlcpy(buf, "nowhere", OSP_SAYTEAM_BUF);
        return;
    }

    if (who->waterlevel)
        Q_strlcpy(buf, "in the water ", OSP_SAYTEAM_BUF);
    else
        *buf = 0;

    VectorSubtract(who->s.origin, hot->s.origin, v);
    if (fabs(v[2]) > fabs(v[0]) && fabs(v[2]) > fabs(v[1]))
        if (v[2] > 0)
            Q_strlcat(buf, "above ", OSP_SAYTEAM_BUF);
        else
            Q_strlcat(buf, "below ", OSP_SAYTEAM_BUF);
    else
        Q_strlcat(buf, "near ", OSP_SAYTEAM_BUF);

    Q_strlcat(buf, "the ", OSP_SAYTEAM_BUF);
    Q_strlcat(buf, item->pickup_name, OSP_SAYTEAM_BUF);
}

// %a -- CTF's CTFSay_Team_Armor, unchanged; its whole string set is present.
// gamex86.dll: 1003F6B9..1003F7E4
// gamei386.so: 0006C0C7..0006C209
static void sayteam_armor(edict_t *who, char *buf)
{
    const gitem_t   *item;
    int         index, cells;
    int         power_armor_type;

    *buf = 0;

    power_armor_type = PowerArmorType(who);
    if (power_armor_type) {
        cells = who->client->pers.inventory[ITEM_INDEX(FindItem("cells"))];
        if (cells)
            Q_snprintf(buf + strlen(buf), OSP_SAYTEAM_BUF - strlen(buf),
                       "%s with %i cells ",
                    (power_armor_type == POWER_ARMOR_SCREEN) ?
                    "Power Screen" : "Power Shield", cells);
    }

    index = ArmorIndex(who);
    if (index) {
        item = GetItemByIndex(index);
        if (item) {
            if (*buf)
                Q_strlcat(buf, "and ", OSP_SAYTEAM_BUF);
            Q_snprintf(buf + strlen(buf), OSP_SAYTEAM_BUF - strlen(buf),
                    "%i units of %s",
                    who->client->pers.inventory[index], item->pickup_name);
        }
    }

    if (!*buf)
        Q_strlcpy(buf, "no armor", OSP_SAYTEAM_BUF);
}

// <INVENTED NAMES> for three file-statics the ELF cannot see: gcc -O3
// inlines all three back into OSP_sayteam_cmd.  The VC6 image has them as
// three separate functions.

// %h -- "dead" below zero, otherwise the health count.
// gamex86.dll: 1003F7E4..1003F823
// gamei386.so: absent
static void sayteam_health(edict_t *who, char *buf)
{
    if (who->health <= 0)
        Q_strlcpy(buf, "dead", OSP_SAYTEAM_BUF);
    else
        Q_snprintf(buf, OSP_SAYTEAM_BUF, "%i health", who->health);
}

// %w -- the weapon in hand, or "none".
// gamex86.dll: 1003F823..1003F866
// gamei386.so: absent
static void sayteam_weapon(edict_t *who, char *buf)
{
    if (who->client->pers.weapon)
        Q_strlcpy(buf, who->client->pers.weapon->pickup_name, OSP_SAYTEAM_BUF);
    else
        Q_strlcpy(buf, "none", OSP_SAYTEAM_BUF);
}

// %r and %t -- whichever rune is held. Both escapes share this one body; the
// two case labels in the caller are separate, the code behind them is not.
// gamex86.dll: 1003F866..1003F933
// gamei386.so: absent
static void sayteam_runes(edict_t *who, char *buf)
{
    if (who->client->ps.stats[STAT_RUNE_RESIST])
        Q_strlcpy(buf, "the RESIST rune", OSP_SAYTEAM_BUF);
    else if (who->client->ps.stats[STAT_RUNE_STRENGTH])
        Q_strlcpy(buf, "the STRENGTH rune", OSP_SAYTEAM_BUF);
    else if (who->client->ps.stats[STAT_RUNE_HASTE])
        Q_strlcpy(buf, "the HASTE rune", OSP_SAYTEAM_BUF);
    else if (who->client->ps.stats[STAT_RUNE_REGEN])
        Q_strlcpy(buf, "the REGEN rune", OSP_SAYTEAM_BUF);
    else if (who->client->ps.stats[STAT_RUNE_VAMPIRE])
        Q_strlcpy(buf, "the VAMPIRE rune", OSP_SAYTEAM_BUF);
    else
        Q_strlcpy(buf, "no runes", OSP_SAYTEAM_BUF);
}

// %n -- the mod's own: name every teammate the caller can actually see, as
// "a, b and c".  The pending-name buffer is what makes the last separator
// " and " rather than ", ".
// gamex86.dll: 1003F933..1003FB12
// gamei386.so: 0006C209..0006C450
static void sayteam_sight(edict_t *who, char *buf)
{
    char    list[1024];
    char    names[1024];
    edict_t *e;
    int     i;
    int     counts;

    // counts, then names[0], then list[0] -- and the last two are ONE chained
    // assignment.
    counts = 0;
    list[0] = names[0] = 0;

    for (i = 1; i <= game.maxclients; i++) {
        e = g_edicts + i;

        if (!e->inuse ||
            e->client->resp.entered != ENTERED_ENTERED ||
            e == who ||
            !loc_CanSee(e, who))
            continue;

        if (names[0]) {
            if (strlen(list) + strlen(names) + 3 < 1024) {
                if (counts)
                    Q_strlcat(list, ", ", sizeof(list));
                Q_strlcat(list, names, sizeof(list));
                names[0] = 0;
            }
            counts++;
        }

        Q_strlcpy(names, e->client->pers.netname, sizeof(names));
    }

    if (names[0]) {
        if (strlen(list) + strlen(names) + 6 < 1024) {
            if (counts)
                Q_strlcat(list, " and ", sizeof(list));
            Q_strlcat(list, names, sizeof(list));
        }

        Q_strlcpy(buf, list, OSP_SAYTEAM_BUF);
    } else
        Q_strlcpy(buf, "no one", OSP_SAYTEAM_BUF);
}

// "say_team".  id CTF's CTFSay_Team: expand the % escapes into outmsg, then
// send the result to everyone on the caller's team.
// gamex86.dll: 1003EF69..1003F349
// gamei386.so: 0006C450..0006C979
void OSP_sayteam_cmd(edict_t *ent, const char *msg)
{
    static const struct {
        char    letter;
        void    (*say)(edict_t *who, char *buf);
    } words[] = {
        { 'l', sayteam_location }, { 'a', sayteam_armor }, { 'h', sayteam_health },
        { 'w', sayteam_weapon }, { 'n', sayteam_sight }, { 'r', sayteam_runes },
        { 't', sayteam_runes }
    };
    char    said[q_countof(words)][OSP_SAYTEAM_BUF];
    char    outmsg[256];
    char    *p;
    size_t  len;
    int     t;
    edict_t *cp;

    for (t = 0; t < q_countof(words); t++)
        said[t][0] = 0;

    len = strlen(msg);
    if (*msg == '"') {
        msg++;
        len--;
        if (len && msg[len - 1] == '"')
            len--;
    }

    // v2.75 took a '%' at the end of a message for the beginning of a word, and read on
    // behind the end.
    for (p = outmsg; len && p < outmsg + sizeof(outmsg) - 1; msg++, len--) {
        if (*msg != '%' || len < 2) {
            *p++ = *msg;
            continue;
        }

        for (t = 0; t < q_countof(words); t++)
            if (Q_tolower(msg[1]) == words[t].letter)
                break;
        if (t == q_countof(words)) {
            *p++ = *msg;    // it is what it looks like
            continue;
        }

        // Each of them is looked up once.  What is near somebody, and whom they can
        // see, takes some time, and a message has room for it a few hundred times.
        if (!said[t][0])
            words[t].say(ent, said[t]);
        Q_strlcpy(p, said[t], outmsg + sizeof(outmsg) - p);
        p += strlen(p);
        msg++;
        len--;
    }
    *p = 0;

    for (t = 1; t <= game.maxclients; t++) {
        cp = g_edicts + t;

        if (!cp->inuse || !cp->client)
            continue;
        if (cp->client->resp.team == ent->client->resp.team)
            gi.cprintf(cp, PRINT_CHAT, "(%s): %s\n", ent->client->pers.netname, outmsg);
    }
}

// CTF's loc_findradius, unchanged, and it really is placed AFTER
// OSP_sayteam_cmd in the real link order.
// gamex86.dll: 1003FB12..1003FBF0
// gamei386.so: 0006C979..0006CA24
static edict_t *loc_findradius(edict_t *from, vec3_t org, float rad)
{
    vec3_t  eorg;
    int     j;

    if (!from)
        from = g_edicts;
    else
        from++;

    for (; from < &g_edicts[globals.num_edicts]; from++) {
        if (!from->inuse)
            continue;

        for (j = 0; j < 3; j++)
            eorg[j] = org[j] - (from->s.origin[j] +
                                (from->mins[j] + from->maxs[j]) * 0.5f);

        if (VectorLength(eorg) > rad)
            continue;

        return from;
    }

    return NULL;
}
