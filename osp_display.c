// osp_display.c -- <INVENTED FILENAME>. The MOTD, match-params and
// scoreboard/player text builders.

#include "g_local.h"
#include "bl_main.h"

int motd_read = 0;
char    match_motd[1024];
char    match_info[1024];

// Read motd.txt into nine 32-column lines and build the whole layout string
// match_motd out of them, followed by the fixed OSP credit block.  motd_center
// picks between a left-aligned "xl 4 " / "yb %d" block that grows upwards from
// the bottom of the screen and a centred "xv 32 " / "yv %d" one that starts at
// y = 64.
// gamex86.dll: 1002D810..1002DDAE
// gamei386.so: 00051608..00051B76
void OSP_setMOTD(void)
{
    char    pagebuf[9][33];
    char    buf[1024];
    int     y;
    int     len = 0;
    int     lines;
    FILE    *f = NULL;
    // The four cvar lookups are DECLARATION INITIALISERS, which is what puts
    // the pooled "motd.txt" address between `motdname` and `center` in the
    // frame: gcc creates a temp while expanding an initialiser, so it lands
    // between the variable it initialises and the next declaration.  Written
    // as plain statements the temp comes after every declared local instead,
    // and real's ELF puts it fourth of five.  The literal is repeated rather
    // than cached -- real's PE pushes two distinct .rdata copies.
    cvar_t  *gamedir = gi.cvar("gamedir", "ospdm", CVAR_SERVERINFO);
    cvar_t  *base = gi.cvar("basedir", ".", 0);
    cvar_t  *motdname = gi.cvar("motd_file", "motd.txt", 0);
    cvar_t  *center = gi.cvar("motd_center", "0", 0);
    int     j;

    if (gamedir && base) {
        char    path[MAX_OSPATH];
        char    *pp = path;
        int     ch = -1;    // block scope: real's PE puts it below path and pp

        Q_snprintf(path, sizeof(path), "%s/%s/%s", base->string,
                   gamedir->string,
                   motdname ? motdname->string : "motd.txt");

        f = fopen(pp, "r");

        if (f) {
            if (!motd_read) {
                gi.dprintf("MOTD: Reading from \"%s\"\n", motdname->string);
                motd_read = 1;
            }
            for (lines = 0; lines < 9; lines++) {
                for (j = 0; j < 33; j++)
                    pagebuf[lines][j] = 0;

                for (j = 0; j < 33; j++) {
                    ch = fgetc(f);
                    if (ch == -1 || ch == '\n')
                        break;
                    pagebuf[lines][j] = ch;
                }

                // Windows' CRT translates CRLF to LF on a text-mode fgetc, so a
                // motd.txt with Windows line endings never shows the CR to this
                // loop there; on Unix fopen's "r" does no such translation.
#ifndef _WIN32
                if (j && pagebuf[lines][j - 1] == '\r')
                    pagebuf[lines][j - 1] = 0;
#endif

                if (j == 33) {
                    pagebuf[lines][32] = 0;
                    while (ch != '\n' && ch != -1)
                        ch = fgetc(f);
                }

                if (ch == -1)
                    break;
            }

            if (j)
                lines++;
            if (lines > 9)
                lines = 9;

            fclose(f);
        } else {
            gi.dprintf("MOTD: Couldn't open \"%s\"\n", motdname->string);
            lines = 0;
        }
    } else {
        gi.dprintf("MOTD: Couldn't find \"%s\"\n", motdname->string);
        lines = 0;
    }

    if (!(int)center->value) {
        y = (9 - lines) * 8 - 136;
        Q_strlcpy(match_motd, "xl 4 ", sizeof(match_motd));

        for (j = 0; j < lines; j++, y += 8) {
            Q_snprintf(buf, sizeof(buf), "yb %d string \"%s\"", y, pagebuf[j]);
            Q_strlcat(match_motd, buf, sizeof(match_motd));
        }
    } else {
        y = 64;
        Q_strlcpy(match_motd, "xv 32 ", sizeof(match_motd));

        for (j = 0; j < lines; j++, y += 8) {
            Q_snprintf(buf, sizeof(buf), "yv %d string \"%s\"", y, pagebuf[j]);
            Q_strlcat(match_motd, buf, sizeof(match_motd));
        }

        Q_strlcat(match_motd, "xl 4 ", sizeof(match_motd));
    }

    Q_strlcat(match_motd,
              "yb -56 string \"OSP Tourney DM v(2.75)\""
              " yb -48 string2 \"Orange Smoothie Productions\""
              "yb -40 string2 \"http://www.OrangeSmoothie.org\""
              "yb -32 string2 \"rhea@OrangeSmoothie.org\"",
              sizeof(match_motd));
    (void)len;
}

// gamex86.dll: 1002DDAE..1002DDCC
// gamei386.so: 00051B78..00051BAB
void OSP_showMOTD(void)
{
    gi.WriteByte(svc_layout);
    gi.WriteString(match_motd);
}

// Build the "match parameters" page shown at the start of a match into
// match_info.  Three layouts, one per mode: the qualifier lists the number of
// qualifying spots, team play lists both teams' head counts and skins and both
// friendly-fire switches, and 1v1 lists the two team names either side of a
// "vs." plus the overtime rule.  Every value is written into tmp, greened by
// adding 128 to each byte, and then substituted into the layout line.
// m_mode 0 (plain deathmatch) builds nothing at all.
// gamex86.dll: 1002DDCC..1002F1FA
// gamei386.so: 00051BAC..00052FEC
void OSP_setShowParams(void)
{
    // Both grow with cvars and with the map's descriptive name, so they are
    // sized for the worst case rather than for the common one.
    char    buf[512];
    char    tmp[256];
    cvar_t  *host;
    int     x;

    host = gi.cvar("hostname", "noname", 0);

    if (m_mode == 1) {
        Q_snprintf(buf, sizeof(buf), "xv 2 yv 0 string \"Match: %s\"", host->string);
        Q_strlcpy(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 8 string2 \"------------------------------\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 16 string \"Number of connected players: %i\"", active_clients);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 24 string \"Number of qualifying spots : %d\"", (int)qualifier_numspots->value);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%s (%s)", level.level_name, level.mapname);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 40 string2 \"Map: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%d", (int)dmflags->value);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 48 string2 \"DM Flags: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)fraglimit->value)
            Q_snprintf(tmp, sizeof(tmp), "%d", (int)fraglimit->value);
        else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 56 string2 \"Fraglimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)timelimit->value) {
            if ((int)timelimit->value == 1)
                Q_snprintf(tmp, sizeof(tmp), "1 minute");
            else
                Q_snprintf(tmp, sizeof(tmp), "%d minutes", (int)timelimit->value);
        } else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 64 string2 \"Timelimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)hook_enable->value)
            Q_snprintf(tmp, sizeof(tmp), "ENABLED");
        else
            Q_snprintf(tmp, sizeof(tmp), "DISABLED");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 72 string2 \"The Hook : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 104 string \"Good Luck!!\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 80 string2 \"Removed Items:\"xv 10 yv 88 string \"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        buf[0] = 0;
        OSP_listDisabledItems(buf);
        Q_strlcat(buf, "\"", sizeof(buf));
        Q_strlcat(match_info, buf, sizeof(match_info));
    } else if (m_mode == 2) {
        Q_snprintf(buf, sizeof(buf), "xv 2 yv 0 string \"Match: %s\"", host->string);
        Q_strlcpy(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 8 string2 \"------------------------------\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "# of players:");
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 16 string \"%s %s %i\"", teams[0].netname, tmp,
                OSP_teamCount(0));
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 24 string \"%s %s %i\"", teams[1].netname, tmp,
                OSP_teamCount(1));
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "skin:");
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 40 string \"%s %s %s\"", teams[0].netname, tmp, teams[0].skin);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 48 string \"%s %s %s\"", teams[1].netname, tmp, teams[1].skin);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%s (%s)", level.level_name, level.mapname);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 64 string2 \"Map: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%d", (int)dmflags->value);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 72 string2 \"DM Flags : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)fraglimit->value)
            Q_snprintf(tmp, sizeof(tmp), "%d", (int)fraglimit->value);
        else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 80 string2 \"Fraglimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)timelimit->value) {
            if ((int)timelimit->value == 1)
                Q_snprintf(tmp, sizeof(tmp), "1 minute");
            else
                Q_snprintf(tmp, sizeof(tmp), "%d minutes", (int)timelimit->value);
        } else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 88 string2 \"Timelimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)hook_enable->value)
            Q_snprintf(tmp, sizeof(tmp), "ENABLED");
        else
            Q_snprintf(tmp, sizeof(tmp), "DISABLED");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 96 string2 \"The Hook : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if (!(int)team_overtime_mode->value)
            Q_snprintf(tmp, sizeof(tmp), "NONE (match can end in a tie)");
        else if ((int)team_overtime_mode->value == 1)
            Q_snprintf(tmp, sizeof(tmp), "Sudden Death (first death decides)");
        else if ((int)team_overtime_time->value == 1)
            Q_snprintf(tmp, sizeof(tmp), "Timed round (1 minute)");
        else
            Q_snprintf(tmp, sizeof(tmp), "Timed round (%d minutes)",
                    (int)team_overtime_time->value);

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 104 string2 \"Overtime : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if (teams[0].osp_m11c)
            Q_snprintf(tmp, sizeof(tmp), "YES");
        else
            Q_snprintf(tmp, sizeof(tmp), "NO");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 112 string2 \"Hurt Team: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if (teams[0].osp_m120)
            Q_snprintf(tmp, sizeof(tmp), "YES");
        else
            Q_snprintf(tmp, sizeof(tmp), "NO");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 120 string2 \"Hurt Self: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 152 string \"Good Luck!!\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 128 string2 \"Removed Items:\"xv 10 yv 136 string \"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        buf[0] = 0;
        OSP_listDisabledItems(buf);
        Q_strlcat(buf, "\"", sizeof(buf));
        Q_strlcat(match_info, buf, sizeof(match_info));
    } else if (m_mode == 3) {
        Q_snprintf(buf, sizeof(buf), "xv 2 yv 0 string \"Match: %s\"", host->string);
        Q_strlcpy(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 8 string2 \"------------------------------\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "vs.");
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 16 string \"*** %s %s %s ***\"", teams[0].netname, tmp,
                teams[1].netname);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%s (%s)", level.level_name, level.mapname);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 32 string2 \"Map: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(tmp, sizeof(tmp), "%d", (int)dmflags->value);
        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 40 string2 \"DM Flags : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)fraglimit->value)
            Q_snprintf(tmp, sizeof(tmp), "%d", (int)fraglimit->value);
        else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 48 string2 \"Fraglimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)timelimit->value) {
            if ((int)timelimit->value == 1)
                Q_snprintf(tmp, sizeof(tmp), "1 minute");
            else
                Q_snprintf(tmp, sizeof(tmp), "%d minutes", (int)timelimit->value);
        } else
            Q_snprintf(tmp, sizeof(tmp), "NONE");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 56 string2 \"Timelimit: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if ((int)hook_enable->value)
            Q_snprintf(tmp, sizeof(tmp), "ENABLED");
        else
            Q_snprintf(tmp, sizeof(tmp), "DISABLED");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 64 string2 \"The Hook : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if (!(int)team_overtime_mode->value)
            Q_snprintf(tmp, sizeof(tmp), "NONE (match can end in a tie)");
        else if ((int)team_overtime_mode->value == 1)
            Q_snprintf(tmp, sizeof(tmp), "Sudden Death (first death decides)");
        else if ((int)team_overtime_time->value == 1)
            Q_snprintf(tmp, sizeof(tmp), "Timed round (1 minute)");
        else
            Q_snprintf(tmp, sizeof(tmp), "Timed round (%d minutes)",
                    (int)team_overtime_time->value);

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 72 string2 \"Overtime : %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        if (teams[0].osp_m120)
            Q_snprintf(tmp, sizeof(tmp), "YES");
        else
            Q_snprintf(tmp, sizeof(tmp), "NO");

        for (x = 0; x < strlen(tmp); x++)
            tmp[x] += 128;
        Q_snprintf(buf, sizeof(buf), "yv 80 string2 \"Hurt Self: %s\"", tmp);
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 112 string \"Good Luck!!\"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        Q_snprintf(buf, sizeof(buf), "yv 88 string2 \"Removed Items:\"xv 10 yv 96 string \"");
        Q_strlcat(match_info, buf, sizeof(match_info));

        buf[0] = 0;
        OSP_listDisabledItems(buf);
        Q_strlcat(buf, "\"", sizeof(buf));
        Q_strlcat(match_info, buf, sizeof(match_info));
    }
}

// gamex86.dll: 1002F1FA..1002F218
// gamei386.so: 00052FEC..0005301F
void OSP_showParams(void)
{
    gi.WriteByte(svc_layout);
    gi.WriteString(match_info);
}

// Render the scoreboard.  `list` is OSP_DoRankSort's ordered client numbers,
// `count` how many of them to draw (capped at ten), `ent` the viewer.  Four
// row layouts: (a) plain DM in progress, (b) intermission, (c) a running
// match, (d) warmup.  resp.osp_r2b0 is the viewer's row cursor and
// resp.osp_r2ac the client number it currently points at, which is what
// OSP_showPlayer then reads.  The page stops growing at 1400 bytes.
// gamex86.dll: 1002F218..1003035E
// gamei386.so: 00053020..00053EC3
void OSP_showScores(int *list, int count, edict_t *ent)
{
    char        rline[200];
    char        chase[32];
    char        headbuf[1024];
    char        buf[1400];
    char        time[32];
    int         nchars;
    int         outlen;
    int         i;
    int         eff;
    int         nframes;
    int         y;
    int         endframe;
    gclient_t   *cl;
    edict_t     *other;

    outlen = 0;
    buf[0] = 0;
    outlen = strlen(buf);

    if (level.intermission_framenum != 0)
        endframe = endlvl_frame;
    else
        endframe = level.framenum;

    if (active_clients)
        ent->client->resp.osp_r2b0 %= active_clients;
    else
        ent->client->resp.osp_r2b0 = -1;

    if (count > 10) {
        count = 10;
        ent->client->resp.osp_r2b0 %= count;
    }

    for (i = 0; i < count; i++) {
        cl = game.clients + list[i];
        other = g_edicts + 1 + list[i];
        y = i * 8 + 34;

        if (i == ent->client->resp.osp_r2b0)
            ent->client->resp.osp_r2ac = list[i] + 1;

        if (i == 9 && ent->client->resp.osp_r208 > 10) {
            other = ent;
            cl = ent->client;
            y += 2;
            i = cl->resp.osp_r208 - 1;
        }

        if (cl->resp.enterframe < sync_frame)
            nframes = endframe - sync_frame + 1;
        else
            nframes = endframe - cl->resp.enterframe + 1;

        if (nframes < 1) {
            nframes = 1;
            cl->resp.enterframe = endframe + 1;
            cl->resp.osp_r2d4 = 1;
        }

        if (cl->resp.score < 1)
            eff = 0;
        else if (!cl->resp.osp_r014 || !(cl->resp.osp_r014 + cl->resp.score))
            eff = 100;
        else
            eff = cl->resp.score * 100 /
                  (cl->resp.score + cl->resp.osp_r014);

        // Row zero doubles as the leader/champion banner.
        if (!i) {
            if (cl->resp.entered == ENTERED_ENTERED) {
                if (level.intermission_framenum == 0)
                    Q_snprintf(headbuf, 1024,
                               "client 80 -16 %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                               "yv -8 string2 \"Frags: %i\"yv 0 string2 \"Eff%% : %i%%\""
                               "yv 8 string2 \"FPH  : %i\"xv 0 yv -24 cstring2 \"Current Leader:\"",
                               list[i], 0, 0, 0, cl->pers.netname, cl->resp.score,
                               eff, cl->resp.score * 36000 / nframes);
                else {
                    OSP_getDateInfo(time);
                    Q_snprintf(headbuf, 1024,
                               "client 80 -16 %i %i %i %i xv 112 picn tag1 xv 114 string \"%s\""
                               "yv -8 string2 \"Frags: %i\"yv 0 string2 \"Eff%% : %i%%\""
                               "yv 8 string2 \"FPH  : %i\"xv 0 yv -24 cstring2 \"Champion:\""
                               "yv 17 cstring2 \"%s\"",
                               list[i], 0, 0, 0, cl->pers.netname, cl->resp.score,
                               eff, cl->resp.score * 36000 / nframes, time);
                }

                nchars = strlen(headbuf);
                memcpy(buf + outlen, headbuf, nchars + 1);
                outlen += nchars;
            }

            if (sync_stat == 8)
                Q_snprintf(headbuf, 1024, "xv -16 yv 26 string \"Player          Frgs Dths Eff%% FPH Time Ping\"xv -40 ");
            else if (level.intermission_framenum != 0)
                Q_snprintf(headbuf, 1024, "xv -24 yv 26 string \"Player          Frgs Dths Eff%% FPH Time Ping\"xv -56 ");
            else if (sync_stat == 4)
                Q_snprintf(headbuf, 1024, "xv 32 yv 26 string \"Player          Frags Deaths Ping\"xv 0 ");
            else
                Q_snprintf(headbuf, 1024, "xv 8 yv 26 string \"Player          Frags Deaths Time Ping\"xv 8 ");

            nchars = strlen(headbuf);
            if (outlen + nchars >= sizeof(buf))
                break;
            memcpy(buf + outlen, headbuf, nchars + 1);
            outlen += nchars;
        }

        if (sync_stat > 2 || level.intermission_framenum != 0) {
            char        mark;

            if ((int)qualifier_numspots->value &&
                cl->resp.osp_r208 <= (int)qualifier_numspots->value)
                mark = '*';
            else
                mark = ' ';

            if (sync_stat == 8) {
                // (a) plain DM: no rank marker, and the selected rline is
                // pulled out to xv -48 with a leading \r / 0x8d.
                if (cl->resp.entered == ENTERED_ENTERED)
                    Q_snprintf(rline, sizeof(rline), "%2i %-16s%4i  %3i %3i%%%4i %3i  %4i",
                            i + 1, cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, eff,
                            cl->resp.score * 36000 / nframes, nframes / 600,
                            cl->ping);
                else if (other->osp_e39c)
                    Q_snprintf(rline, sizeof(rline), "   %-16s<<<Referee>>>      %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->resp.entered == 2)
                    Q_snprintf(rline, sizeof(rline), "   %-16s(Observing)        %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->resp.entered == 16)
                    Q_snprintf(rline, sizeof(rline), "   %-16s(Autocam)          %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->chase_target && cl->chase_target->client) {
                    Q_snprintf(chase, sizeof(chase), "(Chasing %s)",
                               cl->chase_target->client->pers.greenname);

                    if (strlen(cl->chase_target->client->pers.netname) == 15)
                        Q_snprintf(rline, sizeof(rline), "   %-16s%-24s%3i",
                                   cl->pers.netname, chase, cl->ping);
                    else
                        Q_snprintf(rline, sizeof(rline), "   %-16s%-24s%4i",
                                   cl->pers.netname, chase, cl->ping);
                } else
                    Q_snprintf(rline, sizeof(rline), "   %-16s%-24s%4i",
                               cl->pers.netname, "(Waiting)", cl->ping);

                if (other != ent) {
                    if (i == ent->client->resp.osp_r2b0)
                        Q_snprintf(headbuf, 1024,
                                   "xv -48 yv %i string2 \"\x8d%s\"xv -40 ",
                                   y, rline);
                    else
                        Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
                } else {
                    if (i == ent->client->resp.osp_r2b0)
                        Q_snprintf(headbuf, 1024,
                                   "xv -48 yv %i string \"\r%s\"xv -40 ",
                                   y, rline);
                    else
                        Q_snprintf(headbuf, 1024, "yv %i string \"%s\"", y, rline);
                }
            } else if (level.intermission_framenum != 0) {
                // (b) intermission: same columns, rank marker, four spaces.
                if (cl->resp.entered == ENTERED_ENTERED)
                    Q_snprintf(rline, sizeof(rline), "%c%2i %-16s%4i  %3i %3i%%%4i %3i  %4i",
                            mark, i + 1, cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, eff,
                            cl->resp.score * 36000 / nframes, nframes / 600,
                            cl->ping);
                else if (other->osp_e39c)
                    Q_snprintf(rline, sizeof(rline), "    %-16s<<<REFEREE>>>      %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->resp.entered == 2)
                    Q_snprintf(rline, sizeof(rline), "    %-16s(Observing)        %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->resp.entered == 16)
                    Q_snprintf(rline, sizeof(rline), "    %-16s(Autocam)          %3i  %4i",
                            cl->pers.netname, nframes / 600, cl->ping);
                else if (cl->chase_target && cl->chase_target->client) {
                    Q_snprintf(chase, sizeof(chase), "(Chasing %s)",
                               cl->chase_target->client->pers.greenname);

                    if (strlen(cl->chase_target->client->pers.netname) == 15)
                        Q_snprintf(rline, sizeof(rline), "    %-16s%-24s%3i",
                                   cl->pers.netname, chase, cl->ping);
                    else
                        Q_snprintf(rline, sizeof(rline), "    %-16s%-24s%4i",
                                   cl->pers.netname, chase, cl->ping);
                } else
                    Q_snprintf(rline, sizeof(rline), "    %-16s%-24s%4i",
                               cl->pers.netname, "(Waiting)", cl->ping);

                if (other != ent)
                    Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
                else
                    Q_snprintf(headbuf, 1024, "yv %i string \"%s\"", y, rline);
            } else {
                // (c) match running: frags/deaths/ping only.
                if (cl->resp.entered == ENTERED_ENTERED)
                    Q_snprintf(rline, sizeof(rline), "%c%2i %-16s%4i   %3i   %4i", mark, i + 1,
                            cl->pers.netname, cl->resp.score,
                            cl->resp.osp_r014, cl->ping);
                else if (other->osp_e39c)
                    Q_snprintf(rline, sizeof(rline), "    %-16s<<<Referee>>>%4i",
                            cl->pers.netname, cl->ping);
                else if (cl->resp.entered == 2)
                    Q_snprintf(rline, sizeof(rline), "    %-16s(Observing)  %4i",
                            cl->pers.netname, cl->ping);
                else if (cl->resp.entered == 16)
                    Q_snprintf(rline, sizeof(rline), "    %-16s(Autocam)    %4i",
                            cl->pers.netname, cl->ping);
                else {
                    if (cl->chase_target && cl->chase_target->client)
                        Q_snprintf(chase, sizeof(chase), "(Chasing #%d)",
                                   cl->chase_target->client->resp.osp_r208);
                    else
                        Q_strlcpy(chase, "(Waiting)", sizeof(chase));
                    Q_snprintf(rline, sizeof(rline), "    %-16s%-13s%4i",
                               cl->pers.netname, chase, cl->ping);
                }

                if (other != ent)
                    Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
                else
                    Q_snprintf(headbuf, 1024, "yv %i string \"%s\"", y, rline);
            }
        } else {
            // (d) warmup: no rank column, ready state instead of scores.
            // Every arm wraps its OWN rline -- six separate Q_snprintf sites and
            // six separate wrap literals in the PE, no shared tail and no goto.
            if (other->osp_e39c == 1 ||
                (cl->resp.entered != ENTERED_ENTERED && other->osp_e39c == 2)) {
                Q_snprintf(rline, sizeof(rline), "%-16s<<<Referee>>>%3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
            } else if (cl->resp.entered == 2) {
                Q_snprintf(rline, sizeof(rline), "%-16s(Observing)  %3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
            } else if (cl->resp.entered == 16) {
                Q_snprintf(rline, sizeof(rline), "%-16s(Autocam)    %3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
            } else if (cl->chase_target && cl->chase_target->client) {
                Q_snprintf(chase, sizeof(chase), "(Chasing %s)",
                           cl->chase_target->client->pers.greenname);
                Q_snprintf(rline, sizeof(rline), "%-16s%-18s%3i  %4i",
                           cl->pers.netname, chase, nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
            } else if (cl->resp.osp_r20c) {
                Q_snprintf(rline, sizeof(rline), "%-16s*** READY ***%3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string \"%s\"", y, rline);
            } else {
                Q_snprintf(rline, sizeof(rline), "%-16s [NOT READY] %3i  %4i", cl->pers.netname,
                        nframes / 600, cl->ping);
                Q_snprintf(headbuf, 1024, "yv %i string2 \"%s\"", y, rline);
            }
        }

        nchars = strlen(headbuf);
        if (outlen + nchars >= sizeof(buf))
            break;

        memcpy(buf + outlen, headbuf, nchars + 1);
        outlen += nchars;
    }

    if (level.intermission_framenum != 0 && sync_stat != 8)
        ent->client->ps.stats[27] = CS_OSP_ENDINFO;
    else
        ent->client->ps.stats[27] = CS_OSP_VERSION;

    gi.WriteByte(svc_layout);
    gi.WriteString(buf);

    if (level.intermission_framenum != 0 &&
        ent->client->resp.entered == ENTERED_ENTERED) {
        char        *cur;

        Q_strlcpy(old_scores, buf, sizeof(old_scores));

        if ((cur = strchr(old_scores, '\r')))
            * cur = ' ';
    }
}

// Back to the scoreboard.  v2.75 pressed the key for that, `invuse`, and that is what uses the
// selected item when it is not for the scoreboard: whoever looked at somebody who had left
// used up their Quad.
static void OSP_leavePlayer(edict_t *ent)
{
    ent->client->resp.osp_r24c = 0;
    ent->client->resp.osp_r2ac = -1;
    DeathmatchScoreboardMessage(ent, ent->enemy);
}

// The per-player stats page behind "showinfo <n>": name, an underline as
// long as the name, frags/efficiency, deaths/frags-per-hour, suicides/rank,
// one line per weapon the player has fired, and the two damage totals.  Built
// as one layout string and pushed straight down the wire; the caller does the
// unicast.  Efficiency is frags * 100 / (frags + deaths), and frags-per-hour
// is the high-score table's own frags * 36000 / frames.
// gamex86.dll: 1003035E..100309E0
// gamei386.so: 00053EC4..0005441D
void OSP_showPlayer(edict_t *ent)
{
    // All function scope, declared in this order; the names are chosen so
    // that MSVC, which orders frame slots by a hash of the name, lays the
    // frame out the way real's gamex86.dll does.
    int         nframes;
    int         aidx;
    char        txt[256];
    char        name[256];
    char        buf[1400];
    int         cidx;
    unsigned int    k;
    int         endframe;
    float       eff;
    int         y;
    int         frags;
    int         dth;
    int         fph;
    int         selfkills;
    edict_t     *pl;
    int         any;

    any = 0;

    if (ent->client->resp.osp_r2ac < 1) {
        gi.cprintf(ent, PRINT_CHAT, "** Sorry, illegal player view!\n");
        OSP_leavePlayer(ent);
        return;
    }

    pl = g_edicts + ent->client->resp.osp_r2ac;

    if (!pl->inuse || !pl->client) {
        gi.cprintf(ent, PRINT_CHAT, "** Sorry, player has disconnected!\n");
        OSP_leavePlayer(ent);
        return;
    }

    frags = pl->client->resp.score;
    dth = pl->client->resp.osp_r014;
    selfkills = pl->client->resp.osp_r2c0;

    Q_snprintf(name, sizeof(name), "Player: %s (%s)", pl->client->pers.greenname, pl->client->resp.osp_r0f4);
    Q_snprintf(buf, sizeof(buf), "xv 0 yv 0 string2 \"%s\"", name);

    Q_strlcpy(txt, "_", sizeof(txt));
    {
        for (cidx = 0; cidx < strlen(name) - 1 && cidx < 59; cidx++)
            Q_strlcat(txt, "_", sizeof(txt));
    }

    Q_snprintf(name, sizeof(name), "yv 4 string2 \"%s\"", txt);
    Q_strlcat(buf, name, sizeof(buf));

    y = 18;

    // The zero case is a two-part disjunction whose second half is dead --
    // `frags < 1` already covers `!frags` -- and the redundancy is the
    // original's.
    if (frags < 1 || (!dth && !frags))
        eff = 0;
    else
        eff = 100.0f * frags / (0.0f + frags + dth);

    Q_snprintf(txt, sizeof(txt), "yv %d string \"Frags   :%3d     Efficiency: %.1f%%\"",
            y, frags, eff);
    Q_strlcat(buf, txt, sizeof(buf));
    y += 8;

    if (level.intermission_framenum != 0)
        endframe = endlvl_frame;
    else
        endframe = level.framenum;

    if (pl->client->resp.enterframe < sync_frame)
        nframes = endframe - sync_frame + 1;
    else
        nframes = endframe - pl->client->resp.enterframe + 1;

    if (nframes < 1) {
        nframes = 1;
        pl->client->resp.enterframe = endframe + 1;
        pl->client->resp.osp_r2d4 = 1;
    }

    fph = frags * 36000 / nframes;
    Q_snprintf(txt, sizeof(txt), "yv %d string \"Deaths  :%3d     Frags/Hour: %d\"",
            y, dth, fph);
    Q_strlcat(buf, txt, sizeof(buf));
    y += 8;

    Q_snprintf(txt, sizeof(txt), "yv %d string \"Suicides: %2d     Rank: %d/%d\"",
            y, selfkills, pl->client->resp.osp_r208, active_clients);
    Q_strlcat(buf, txt, sizeof(buf));
    y += 16;

    cidx = pl->client->resp.clientid;
    if (cidx < 0 || cidx >= q_countof(p_acc)) {
        gi.cprintf(ent, PRINT_CHAT, "** Sorry, no stats for that player!\n");
        OSP_leavePlayer(ent);
        return;
    }

    for (k = 0; k < 10; k++) {
        aidx = a_info[k].index;
        if (p_acc[cidx].shots[aidx]) {
            Q_snprintf(txt, sizeof(txt), "yv %d string \"%s %.1f%% (%d/%d hits)\"", y,
                    a_info[k].name,
                    (double)(100 * p_acc[cidx].hits[aidx]) /
                    p_acc[cidx].shots[aidx],
                    p_acc[cidx].hits[aidx],
                    p_acc[cidx].shots[aidx]);
            Q_strlcat(buf, txt, sizeof(buf));
            any = 1;
            y += 8;
        }
    }

    if (!any) {
        Q_snprintf(txt, sizeof(txt), "yv %d string \"Hasn't taken a shot.\"", y);
        Q_strlcat(buf, txt, sizeof(buf));
        y += 8;
    } else {
        y += 8;
        Q_snprintf(txt, sizeof(txt), "yv %d string2 \"Total damage given: %d\"", y,
                p_acc[cidx].dgiven);
        Q_strlcat(buf, txt, sizeof(buf));
        y += 8;
        Q_snprintf(txt, sizeof(txt), "yv %d string2 \"Total damage rcvd : %d\"", y,
                p_acc[cidx].dtaken);
        Q_strlcat(buf, txt, sizeof(buf));
        y += 8;
    }

    y += 8;
    Q_snprintf(txt, sizeof(txt), "yv %d cstring \"\x90 CONTINUE \x91\"", y);
    Q_strlcat(buf, txt, sizeof(buf));

    gi.WriteByte(svc_layout);
    gi.WriteString(buf);
}
