

#include "g_local.h"
#include "bl_main.h"
#include "bl_redirgi.h"
#include "bl_spawn.h"

int endlvl_frame = 0;
int end_timeout = -1;
int match_paused = 0;
int ot_count = 0;
float   pause_time = 0;

game_locals_t   game;
level_locals_t  level;
game_import_t   gi;
game_export_t   globals;
spawn_temp_t    st;

int sm_meat_index;
int meansOfDeath;

edict_t     *g_edicts;

cvar_t  *deathmatch;
cvar_t  *coop;
cvar_t  *dmflags;
cvar_t  *skill;
cvar_t  *fraglimit;
cvar_t  *timelimit;
cvar_t  *password;
cvar_t  *spectator_password;
cvar_t  *needpass;
cvar_t  *maxspectators;
cvar_t  *sv_maplist;
cvar_t  *maxclients;
cvar_t  *maxentities;
cvar_t  *g_select_empty;
cvar_t  *g_protocol_extensions;
cvar_t  *dedicated;

cvar_t  *filterban;

cvar_t  *sv_maxvelocity;
cvar_t  *sv_gravity;

cvar_t  *sv_rollspeed;
cvar_t  *sv_rollangle;
cvar_t  *gun_x;
cvar_t  *gun_y;
cvar_t  *gun_z;

cvar_t  *run_pitch;
cvar_t  *run_roll;
cvar_t  *bob_up;
cvar_t  *bob_pitch;
cvar_t  *bob_roll;

cvar_t  *sv_cheats;


cvar_t  *sv_features;

static void G_RunFrame(void);

//===================================================================

// gamex86.dll: 10015960..10015B51
// gamei386.so: 00022254..00022534
static void ShutdownGame(void)
{
    char    reason[128];

    BotUnloadAllLibraries();
    gi.dprintf("==== ShutdownGame ====\n");

    sl_GameEnd(&gi, level);

    if (!level.intermission_framenum)
        OSP_Stats_AccuracyAll();

    if (gi.argc() && strcmp(gi.argv(0), "map") != 0)
        Q_strlcpy(reason, gi.argv(0), sizeof(reason));
    else if (gi.argc())
        Q_strlcpy(reason, "manual_map", sizeof(reason));
    else
        Q_strlcpy(reason, "server", sizeof(reason));

    OSP_Stats_MatchEnd(reason);

    if (server_log) {
        char        date[32];
        time_t      now;
        struct tm   *tm;

        time(&now);
        tm = localtime(&now);
        Q_snprintf(date, sizeof(date), "%.19s", tm ? asctime(tm) : "");
        OSP_logAdminLog("Shutdown: %s (%s)", reason, date);
    }

    OSP_Stats_Shutdown(reason);

    // Somebody who starts the server anew by hand wants the configuration that it
    // has then, and not to be led back from it.  But a file that was voted for may
    // have a `map` in it, which does the same, and sv_recycle has `gamemap` do it.
    if (manual_map != 2 && strcmp(reason, "gamemap"))
        gi.cvar_set("__current_config", "default");

    memset(&game, 0, sizeof(game));

    gi.FreeTags(TAG_LEVEL);
    gi.FreeTags(TAG_GAME);
}

/*
============
InitGame

This will be called when the dll is first loaded, which
only happens when a new game is started or a save game
is loaded.
============
*/
static void InitGame(void)
{
    int features = G_FEATURES;

    gi.dprintf("==== InitGame ====\n");

    Q_srand(time(NULL));

    gun_x = gi.cvar("gun_x", "0", 0);
    gun_y = gi.cvar("gun_y", "0", 0);
    gun_z = gi.cvar("gun_z", "0", 0);

    //FIXME: sv_ prefix is wrong for these
    sv_rollspeed = gi.cvar("sv_rollspeed", "200", 0);
    sv_rollangle = gi.cvar("sv_rollangle", "2", 0);
    sv_maxvelocity = gi.cvar("sv_maxvelocity", "2000", 0);
    sv_gravity = gi.cvar("sv_gravity", "800", 0);

    // noset vars
    dedicated = gi.cvar("dedicated", "0", CVAR_NOSET);

    // latched vars
    sv_cheats = gi.cvar("cheats", "0", CVAR_SERVERINFO | CVAR_LATCH);
    gi.cvar("gamename", GAMEVERSION, CVAR_SERVERINFO | CVAR_LATCH);
    gi.cvar("gamedate", __DATE__, CVAR_SERVERINFO | CVAR_LATCH);

    // tourney raises the default and drops the latch, and is deathmatch-only
    maxclients = gi.cvar("maxclients", "8", CVAR_SERVERINFO);
    maxspectators = gi.cvar("maxspectators", "4", CVAR_SERVERINFO);
    deathmatch = gi.cvar("deathmatch", "1", 0);
    gi.cvar_set("deathmatch", "1");
    coop = gi.cvar("coop", "0", CVAR_LATCH);
    skill = gi.cvar("skill", "1", CVAR_LATCH);
    maxentities = gi.cvar("maxentities", "1024", CVAR_LATCH);

    // change anytime vars
    dmflags = gi.cvar("dmflags", "0", CVAR_SERVERINFO);
    fraglimit = gi.cvar("fraglimit", "0", CVAR_SERVERINFO);
    timelimit = gi.cvar("timelimit", "0", CVAR_SERVERINFO);
    password = gi.cvar("password", "", CVAR_USERINFO);
    spectator_password = gi.cvar("spectator_password", "", CVAR_USERINFO);
    needpass = gi.cvar("needpass", "0", CVAR_SERVERINFO);
    filterban = gi.cvar("filterban", "1", 0);

    g_select_empty = gi.cvar("g_select_empty", "0", CVAR_ARCHIVE);
    g_protocol_extensions = gi.cvar("g_protocol_extensions", "0", CVAR_LATCH);

    run_pitch = gi.cvar("run_pitch", "0.002", 0);
    run_roll = gi.cvar("run_roll", "0.005", 0);
    bob_up  = gi.cvar("bob_up", "0.005", 0);
    bob_pitch = gi.cvar("bob_pitch", "0.002", 0);
    bob_roll = gi.cvar("bob_roll", "0.002", 0);

    // flood control
    flood_msgs = gi.cvar("flood_msgs", "4", 0);
    flood_persecond = gi.cvar("flood_persecond", "4", 0);
    flood_waitdelay = gi.cvar("flood_waitdelay", "10", 0);

    // dm map list
    sv_maplist = gi.cvar("sv_maplist", "", 0);

    // obtain server features
    sv_features = gi.cvar("sv_features", NULL, 0);

    // enable protocol extensions if supported
    if (sv_features && (int)sv_features->value & GMF_PROTOCOL_EXTENSIONS && (int)g_protocol_extensions->value) {
        features |= GMF_PROTOCOL_EXTENSIONS;
        game.csr = cs_remap_new;
    } else {
        game.csr = cs_remap_old;
    }

    // export our own features
    gi.cvar_forceset("g_features", va("%d", features));

    // items
    InitItems();

    game.helpmessage1[0] = 0;
    game.helpmessage2[0] = 0;

    // initialize all entities for this game
    game.maxclients = maxclients->value;
    game.maxentities = Q_clip(maxentities->value, game.maxclients + 1, game.csr.max_edicts);
    g_edicts = gi.TagMalloc(game.maxentities * sizeof(g_edicts[0]), TAG_GAME);
    globals.edicts = g_edicts;
    globals.max_edicts = game.maxentities;

    // initialize all clients for this game
    game.clients = gi.TagMalloc(game.maxclients * sizeof(game.clients[0]), TAG_GAME);
    globals.num_edicts = game.maxclients + 1;

    BotSetup();
    OSP_loadMaps();
    OSP_gameInit();

    sl_Logging(&gi, "OSP Tourney DM");

    gi.dprintf("\n=============================\n");
    gi.dprintf(" Gladiator Bot by Mr Elusive\n");
    gi.dprintf("=============================\n\n");
}

// Q2PRO calls this once a level, when a client has loaded it.  Yamagi's server and id's own
// do so whenever a client sends `begin`, and in v2.75 that took somebody out of a fight
// unharmed, as often as they liked.  They were counted once more each time, and had
// another number.
static void EngineClientBegin(edict_t *ent)
{
    if (!ent->inuse)
        ClientBegin(ent);
}

/*
=================
GetGameAPI

Returns a pointer to the structure with all entry points
and global variables
=================
*/
// gamex86.dll: 10015B51..10015C22
// gamei386.so: 00022534..00022669
q_exported game_export_t *GetGameAPI(game_import_t *import)
{
    gi = *import;

    BotRedirectGameImport();

    globals.apiversion = GAME_API_VERSION;
    globals.Init = InitGame;
    globals.Shutdown = ShutdownGame;
    globals.SpawnEntities = SpawnEntities;

    globals.WriteGame = WriteGame;
    globals.ReadGame = ReadGame;
    globals.WriteLevel = WriteLevel;
    globals.ReadLevel = ReadLevel;

    globals.ClientThink = ClientThink;
    globals.ClientConnect = ClientConnect;
    globals.ClientUserinfoChanged = ClientUserinfoChanged;
    globals.ClientDisconnect = ClientDisconnect;
    globals.ClientBegin = EngineClientBegin;
    globals.ClientCommand = ClientCommand;

    globals.RunFrame = G_RunFrame;

    globals.ServerCommand = ServerCommand;

    globals.edict_size = sizeof(edict_t);

    return &globals;
}

#ifndef GAME_HARD_LINKED
// this is only here so the functions in q_shared.c can link
void Com_LPrintf(print_type_t type, const char *fmt, ...)
{
    va_list     argptr;
    char        text[MAX_STRING_CHARS];

    if (type == PRINT_DEVELOPER) {
        return;
    }

    va_start(argptr, fmt);
    Q_vsnprintf(text, sizeof(text), fmt, argptr);
    va_end(argptr);

    gi.dprintf("%s", text);
}

// gamex86.dll: 10015C73..10015CC2
// gamei386.so: 000226B8..000226FF
void Com_Error(error_type_t type, const char *fmt, ...)
{
    va_list     argptr;
    char        text[MAX_STRING_CHARS];

    va_start(argptr, fmt);
    Q_vsnprintf(text, sizeof(text), fmt, argptr);
    va_end(argptr);

    gi.error("%s", text);
}
#endif

//======================================================================

/*
=================
ClientEndServerFrames
=================
*/
// gamex86.dll: 10015CC2..10015D26
// gamei386.so: 00022700..0002277F
static void ClientEndServerFrames(void)
{
    int     i;
    edict_t *ent;

    // calc the player views now that all pushing
    // and damage has been added
    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client)
            continue;
        ClientEndServerFrame(ent);
    }
}

// vanilla's CreateTargetChangeLevel helper is gone from the real source:
// each of the three sites in EndDMLevel is G_Spawn / classname / map written
// out.

/*
=================
EndDMLevel

The timelimit or fraglimit has been exceeded
=================
*/
// gamex86.dll: 10015D26..10015E29
// gamei386.so: 00022780..000228A2
void EndDMLevel(void)
{
    edict_t     *ent;

    ent = NULL;
    EnitityListClean();
    endlvl_frame = level.framenum;

    if (hs_mode && !manual_map)
        OSP_updateHighScores();

    // stay on same level flag
    if (((int)dmflags->value & DF_SAME_LEVEL) && manual_map != 1) {
        ent = G_Spawn();
        ent->classname = "target_changelevel";
        ent->map = level.mapname;
    }

    if (!ent)
        ent = NextMap();

    if (!ent) {
        if (level.nextmap[0]) {     // go to a specific map
            ent = G_Spawn();
            ent->classname = "target_changelevel";
            ent->map = level.nextmap;
        } else {
            // search for a changelevel
            ent = G_Find(NULL, FOFS(classname), "target_changelevel");

            if (!ent) {
                // the map designer didn't include a changelevel, so create
                // a fake ent that goes back to the same level
                ent = G_Spawn();
                ent->classname = "target_changelevel";
                ent->map = level.mapname;
            }
        }
    }

    BeginIntermission(ent);
}

/*
=================
CheckDMRules
=================
*/
// gamex86.dll: 10015E29..100161D0
// gamei386.so: 000228A4..00022CB0
static void CheckDMRules(void)
{
    int         i;

    if (level.intermission_framenum)
        return;

    if (timelimit->value) {
        if (sync_stat > 2) {
            if (level.time - sync_time >=
                (timelimit->value + overtime_timer) * 60 &&
                !frag_offset) {
                if (m_mode > 1) {
                    if (teams[0].osp_m0f8 == teams[1].osp_m0f8) {
                        if (OSP_overtimeWork(ot_count)) {
                            ot_count++;
                            return;
                        }
                    }

                    OSP_findTeamWinner();
                }

                ot_count = 0;
                gi.bprintf(PRINT_HIGH, "Timelimit hit.\n");
                sl_SoftGameEnd(&gi, level);
                OSP_Stats_AccuracyAll();
                if (!overtime_timer)
                    OSP_Stats_MatchEnd("timelimit");
                else
                    OSP_Stats_MatchEnd("overtime timelimit");
                EndDMLevel();
                return;
            }
            goto fraglimit_check;
        }
    }

    if (connected_clients - botglobals.numbots <= 0 &&
        level.time > 3600) {
        ot_count = 0;
        gi.bprintf(PRINT_HIGH, "Inactive client timelimit hit.\n");
        sl_SoftGameEnd(&gi, level);
        OSP_Stats_MatchEnd("inactive client timelimit");
        EndDMLevel();
        return;
    }

fraglimit_check:
    if (fraglimit->value || frag_offset) {
        if (m_mode < 2) {
            for (i = 0; i < game.maxclients; i++) {
                gclient_t   *cl;

                cl = game.clients + i;
                if (!g_edicts[i + 1].inuse)
                    continue;

                if (cl->resp.score >= fraglimit->value) {
                    gi.bprintf(PRINT_HIGH, "Fraglimit hit.\n");
                    sl_SoftGameEnd(&gi, level);
                    OSP_Stats_AccuracyAll();
                    OSP_Stats_MatchEnd("fraglimit");
                    EndDMLevel();
                    return;
                }
            }
        } else if (frag_offset) {
            if (teams[0].osp_m0f8 != teams[1].osp_m0f8) {
                OSP_findTeamWinner();
                gi.bprintf(PRINT_HIGH, "We have a sudden-death winner!\n");
                sl_SoftGameEnd(&gi, level);
                OSP_Stats_AccuracyAll();
                OSP_Stats_MatchEnd("sudden death fraglimit");
                EndDMLevel();
                return;
            }
        } else {
            if (teams[0].osp_m0f8 >= fraglimit->value + frag_offset ||
                teams[1].osp_m0f8 >= fraglimit->value + frag_offset) {
                OSP_findTeamWinner();
                gi.bprintf(PRINT_HIGH, "Team fraglimit hit.\n");
                sl_SoftGameEnd(&gi, level);
                OSP_Stats_AccuracyAll();
                OSP_Stats_MatchEnd("team fraglimit");
                EndDMLevel();
            }
        }
    }
}

/*
=============
ExitLevel
=============
*/
// gamex86.dll: 100161D0..10016302
// gamei386.so: 00022CB0..00022E26
static void ExitLevel(void)
{
    int     i;
    edict_t *ent;
    char    command[256];

    Q_snprintf(command, sizeof(command), "gamemap \"%s\"\n", level.changemap);
    gi.AddCommandString(command);
    level.changemap = NULL;
    level.exitintermission = 0;
    level.intermission_framenum = 0;

    // clear some things before going to next level
    for (i = 0; i < game.maxclients; i++) {
        ent = g_edicts + 1 + i;
        if (!ent->inuse)
            continue;
        if (ent->health > ent->client->pers.max_health)
            ent->health = ent->client->pers.max_health;
        ent->client->resp.score = ent->client->pers.score = 0;
        PlayerResetGrapple(ent);
    }

}

/*
================
G_RunFrame

Advances the world by 0.1 seconds
================
*/
// gamex86.dll: 10016302..10017330
// gamei386.so: 00022E28..00024162
static void G_RunFrame(void)
{
    int     i;
    edict_t *ent;

    osp_frames++;
    BotSendPrints();
    OSP_dropThrownOut();
    OSP_countLoading();

    if (match_paused < 2) {
        level.framenum++;
        level.time = level.framenum * FRAMETIME;

        if ((int)console_timestamp->value &&
            console_stampcount < level.framenum) {
            console_stampcount = level.framenum +
                                 (int)console_timestamp->value * 600;
            OSP_consoleStamp();
        }

        // Two nested ifs, not one &&: gcc frees `command`'s stack slot when
        // the outer block closes, and the exitintermission buffer reuses it.
        if (level.framenum == 25) {
            if (bots_botfile->string && bots_loadstat == 1) {
                char    command[256];

                gi.bprintf(PRINT_HIGH, "Loading bots...\n");
                // Quoted, like the other two exec sites: `bots_botfile` is an
                // operator-set filename and one containing a space would otherwise
                // split into two tokens.  The leading space is 1999's and is kept
                // -- the tokenizer discards it and it is how the command reads in
                // the shipped binary.
                Q_snprintf(command, sizeof(command), " exec \"%s\"\n",
                           bots_botfile->string);
                gi.AddCommandString(command);
            }
        }

        if (!level.intermission_framenum)
            OSP_updateClock();

        if (vote_inprogress && level.framenum > vote_frametime &&
            !level.intermission_framenum) {
            gi.bprintf(PRINT_HIGH, "Time up. Vote failed. No changes made.\n");
            OSP_Stats_Vote("Fail", 0, 0);
            OSP_clearVotes();
            OSP_closeMenus();
        }

        if (m_mode > 1)
            OSP_updateTeamFrags();

        if (sync_stat < 4 && !level.intermission_framenum)
            OSP_checkSync();

        if (level.exitintermission) {
            OSP_serverbotsRemove();
            ot_count = 0;

            // The config vote's exit path.  It re-reads maps.txt HERE because
            // the `exec` that changed the configuration has already run, so
            // the rotation this picks from is the new config's.
            //
            // *** `gamemap`, NOT `map`, AND THE FLAGS ARE CLEARED HERE. ***
            //
            // This arm `return`s, and returning is what stops ExitLevel() from
            // running -- and ExitLevel() is where `exitintermission` and
            // `intermission_framenum` are cleared.  So an arm that returns
            // without clearing them is re-entered on the NEXT frame, and on
            // every frame after that.
            //
            // With `map` that loop never ends.  Q2PRO ignores a `map` issued
            // while a game is running unless `sv_allow_map` is set -- and it
            // defaults to 0 on a DEDICATED server, which is the only kind that
            // matters here: `should_really_restart()` prints "Using 'map' will
            // cause full server restart" and returns -1, so the level does not
            // change, the flags stay set, and this arm re-reads maps.txt off
            // the disk and re-issues the ignored command for ever.  A passed
            // config vote left the server wedged in the intermission.
            //
            // On an OLD engine (Yamagi Quake II, r1q2, id 3.20) `map` is not
            // ignored -- but it is still wrong, because there it means a FULL
            // server restart that drops every connected client.  `gamemap` is
            // id's own 3.20 command and is what both families want; ExitLevel()
            // below has always spelled it that way, and these two were the only
            // `map` commands in the tree, which is why the difference survived
            // -- there was nothing to compare them against but each other.
            if (manual_map == 2) {
                char    command[256];
                edict_t *nextent;

                // This level ends like any other.  OSP_endClean takes the flag
                // back with everything else, but SpawnEntities has yet to see it.
                OSP_endClean();
                manual_map = 2;

                OSP_loadMaps();
                nextent = NextMap();
                level.exitintermission = 0;
                level.intermission_framenum = 0;
                Q_snprintf(command, sizeof(command), "gamemap \"%s\"\n",
                           nextent ? nextent->map : level.mapname);
                gi.AddCommandString(command);
                return;
            }

            if (((int)dmflags->value & DF_SAME_LEVEL) && manual_map != 1 &&
                level.framenum < 64000 &&
                connected_clients - botglobals.numbots > 0) {
                OSP_endClean();
                // The level's clock goes on.  A match sets these when it starts,
                // but without one the round is on from here, and v2.75 measured
                // it from the start of the level: after the time limit had been
                // hit once, every further round was over as soon as it began.
                if (sync_stat == 8) {
                    sync_time = level.time;
                    sync_frame = level.framenum;
                }
                level.changemap = NULL;
                level.exitintermission = 0;
                level.intermission_framenum = 0;
                ClientEndServerFrames();
                botglobals.numbots = 0;
                OSP_Stats_GameInit();
                sl_GameStart(&gi, level);
                if (m_mode < 1)
                    OSP_Stats_MatchStart();
                OSP_consoleStamp();

                for (i = 0; i < game.maxclients; i++) {
                    ent = g_edicts + 1 + i;
                    if (!ent->inuse)
                        continue;
                    if (ent->health > ent->client->pers.max_health)
                        ent->health = ent->client->pers.max_health;
                    ent->client->resp.score = ent->client->pers.score = 0;
                    ent->client->resp.osp_r030 = 0;
                    PlayerResetGrapple(ent);
                    ClientBegin(ent);
                }

                // All items are there for the next round.  v2.75 did this with whatever had
                // something to think: a grenade in the air went off, a lift on its way
                // stopped short, and every door got one more trigger each time, until the
                // server had no room for more entities and ended.
                ent = g_edicts + ((int)game.maxclients + 1);
                for (i = (int)(game.maxclients + 1); i < globals.num_edicts;
                     i++, ent++) {
                    // EndDMLevel has made one of these, which stayed for good
                    if (ent->inuse && !ent->targetname && ent->classname &&
                        !strcmp(ent->classname, "target_changelevel")) {
                        G_FreeEdict(ent);
                        continue;
                    }
                    if (!ent->inuse || !ent->think || !ent->item)
                        continue;
                    if ((!ent->team || ent == ent->teammaster) &&
                        !OSP_disableItems(ent))
                        ent->nextthink = level.framenum - 1.0f;
                }
                return;
            }

            if ((int)vote_config_default->value &&
                vote_config_defaultname->string &&
                strcmp(vote_config_defaultname->string, "default") &&
                strcmp(__current_config->string, "default") &&
                !(connected_clients - botglobals.numbots)) {
                char    command[256];

                OSP_endClean();
                manual_map = 2;     // the next level has another configuration
                gi.cvar_set("__current_config", "default");
                gi.dprintf("Changing back to default config: %s\n",
                           vote_config_defaultname->string);
                // QUOTED.  A config name is a filename out of
                // serverconfigs.txt; unquoted, one containing a space splits
                // into two tokens and `exec` gets the wrong name.
                Q_snprintf(command, sizeof(command), "exec \"%s\"\n",
                           vote_config_defaultname->string);
                gi.AddCommandString(command);
                // The same two repairs as the `manual_map == 2` arm above, for
                // the same two reasons: `map` is ignored mid-game by Q2PRO and
                // is a client-dropping full restart on the old engines, and
                // returning past ExitLevel() means this arm owns the clearing.
                // Reloading the SAME map is still a level change -- it is how
                // the default config's settings take effect.
                level.exitintermission = 0;
                level.intermission_framenum = 0;
                Q_snprintf(command, sizeof(command), "gamemap \"%s\"\n",
                           level.mapname);
                gi.AddCommandString(command);
                return;
            }

            OSP_endClean();
            ExitLevel();
            return;
        }

        AddQueuedBots();
        BotLib_BotStartFrame(level.time);

        ent = g_edicts;
        for (i = 0; i < globals.num_edicts && ent; i++, ent++) {
            if (!ent->inuse || !ent->classname)
                continue;

            level.current_entity = ent;

            if (ent->classname && !strncmp(ent->classname, "hook", 4)) {
                if (ent != ent->owner->client->grapple || !ent->owner->inuse) {
                    G_FreeEdict(ent);
                    continue;
                } else {
                    // Declared in this else, in this order: the four slots are
                    // freed when the hook block closes, and the match-restart
                    // block's `command[32]` is carved out of them.
                    vec3_t  start;
                    vec3_t  forward;
                    vec3_t  rvec;
                    vec3_t  offset;

                    AngleVectors(ent->owner->client->v_angle, forward, rvec, NULL);
                    VectorSet(offset, 24, 8, ent->owner->viewheight - 8);
                    P_ProjectSource(ent->owner->client, ent->owner->s.origin, offset,
                                    forward, rvec, start);
                    VectorSubtract(start, ent->owner->s.origin, offset);
                    VectorAdd(offset, ent->owner->s.origin, ent->s.old_origin);
                }
            } else if (!(ent->flags & FL_OLDORGNOTSET) && !(ent->s.renderfx & RF_BEAM))
                VectorCopy(ent->s.origin, ent->s.old_origin);

            if ((ent->groundentity) && (ent->groundentity->linkcount != ent->groundentity_linkcount))
                ent->groundentity = NULL;

            if (i > 0 && i <= game.maxclients) {
                ClientBeginServerFrame(ent);
                continue;
            }

            G_RunEntity(ent);
        }

        // One gate over BOTH bot loops: with no bots the client loop is
        // skipped too (real's `je` lands on the bots_loadstat test).
        if (botglobals.numbots) {
            ent = g_edicts;
            for (i = 0; i < globals.num_edicts && ent; i++, ent++) {
                if (ent->inuse && !(ent->svflags & SVF_NOCLIENT))
                    BotLib_BotUpdateEntity(ent);
                else if (i > 0 && i <= game.maxclients)
                    BotLib_BotLoseClient(ent);
            }

            for (i = 0; i < game.maxclients; i++) {
                ent = g_edicts + (i + 1);
                if (ent->inuse && (ent->flags & FL_BOT) && BotStarted(ent)) {
                    BotLib_BotUpdateClient(ent);
                    BotLib_BotAI(ent, FRAMETIME);
                    BotExecuteInput(ent);
                }
            }
        }

        if (bots_loadstat > 1 && (int)bots_minplayers->value &&
            (((level.framenum > bots_delaytime) && (int)dedicated->value) ||
             ((level.framenum > 25) && !(int)dedicated->value)) &&
            !level.intermission_framenum && !level.exitintermission)
            CheckMinimumPlayers();

        CheckDMRules();

        ClientEndServerFrames();

        if (match_paused == 1) {
            match_paused = 2;

            if (who_paused == -1)
                gi.configstring(CS_OSP_CLOCK, "Pause");
            else if (who_paused == -2)
                gi.configstring(CS_OSP_CLOCK, " Wait");

            {
                edict_t *ent;

                for (i = 1; i <= game.maxclients; i++) {
                    ent = g_edicts + i;
                    if (!ent->inuse || !ent->client)
                        continue;

                    ent->client->ps.pmove.pm_type = PM_FREEZE;
                    ent->client->ps.pmove.pm_flags |= PMF_NO_PREDICTION;
                }
            }
        }
        return;
    }

    if (level.intermission_framenum) {
        edict_t *ent;

        match_paused = 0;
        who_paused = -1;
        end_timeout = -1;

        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;
            if (!ent->inuse || !ent->client)
                continue;

            ent->client->ps.pmove.pm_flags &= ~PMF_NO_PREDICTION;
        }
        return;
    }

    if (match_paused == 3) {
        if (end_timeout == -1)
            end_timeout = 51;
        end_timeout--;

        if (!end_timeout) {
            edict_t *ent;

            match_paused = 0;
            who_paused = -1;
            for (i = 1; i <= game.maxclients; i++) {
                ent = g_edicts + i;
                if (!ent->inuse || !ent->client)
                    continue;

                ent->client->ps.pmove.pm_flags &= ~PMF_NO_PREDICTION;
            }
            gi.bprintf(PRINT_CHAT, "**** MATCH HAS RESTARTED!! ****\n");
            end_timeout = -1;
            return;
        }

        if (!(end_timeout % 10)) {
            // buf[64], and the per-iteration `command` is 32 bytes, not 48.
            char    buf[64];
            edict_t *ent;

            if (end_timeout / 10 != 1)
                Q_snprintf(buf, sizeof(buf),
                           "Match restarting in %d seconds.\n",
                           end_timeout / 10);
            else
                Q_snprintf(buf, sizeof(buf),
                           "Match restarting in %d second!\n",
                           end_timeout / 10);
            for (i = 1; i <= game.maxclients; i++) {
                ent = g_edicts + i;
                if (!ent->inuse || !ent->client)
                    continue;
                gi.centerprintf(ent, "%s", buf);
                gi.WriteByte(svc_stufftext);
                gi.WriteString("play misc/secret.wav\n");
                gi.unicast(ent, false);
            }
        }
        ClientEndServerFrames();
        return;
    }

    if (who_paused == -1) {
        ClientEndServerFrames();
        return;
    }

    // Each of the three pause countdowns truncates pause_time ONCE into its own
    // int local and reuses it.  (`secs` is an invented name.)
    if (who_paused == -2) {
        int     secs = (int)pause_time;

        if (pause_time - secs < FRAMETIME && !(secs % 10)) {
            char    buf[128];
            edict_t *ent;

            Q_snprintf(buf, sizeof(buf),
                       "Waiting for %s to reconnect.\n(%d seconds)\n",
                       reconn_player, secs);
            for (i = 1; i <= game.maxclients; i++) {
                ent = g_edicts + i;
                if (!ent->inuse || !ent->client)
                    continue;

                gi.centerprintf(ent, "%s", buf);
            }
        }
        pause_time -= FRAMETIME;
        if (pause_time < FRAMETIME) {
            edict_t *ent;

            match_paused = 0;
            who_paused = -1;
            for (i = 1; i <= game.maxclients; i++) {
                ent = g_edicts + i;
                if (!ent->inuse || !ent->client ||
                    ent->client->resp.entered > 2)
                    continue;

                ent->client->ps.pmove.pm_flags &= ~PMF_NO_PREDICTION;
            }
            gi.bprintf(PRINT_HIGH, "No reconnect. Match terminated.\n");
            OSP_checkHalt(reconn_index);
        }
        ClientEndServerFrames();
        return;
    }

    {
        int     secs = (int)pause_time;

        if (pause_time - secs < FRAMETIME) {
            char    message[16];

            Q_snprintf(message, sizeof(message), "TO %.2d", secs);
            gi.configstring(CS_OSP_CLOCK, message);
        }
    }
    pause_time -= FRAMETIME;
    if (pause_time < FRAMETIME)
        match_paused = 3;
    ClientEndServerFrames();
}
