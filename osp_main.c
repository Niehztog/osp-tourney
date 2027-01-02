// osp_main.c -- <INVENTED FILENAME>. The mod's core: the config loader, the
// cvar registration, the match-state machine, the item enable/disable layer,
// the player-ID overlay and the scoreboard/params builders.

#include "g_local.h"
#include "bl_main.h"
#include "bl_spawn.h"

int blink_on_count = 9;
int blink_off_count = 0;
int bots_votedin = 0;
int bots_delaytime = 15;
int bots_loadstat = 0;
int client_maxframes = 0;
int console_stampcount = 0;
int maxconn_clients = 0;
int reconn_index = 2;
int connected_clients = 0;
int active_clients = 0;
int bot_watch = 1;
int m_mode = 0;
int sync_stat = 8;
int sync_frame = 0;
int sync_startframe = 0;
float   sync_time = 0;
int time_update = 0;
int time_blink = 0;
int rune_stat = 0;
int start_count = 0;
int start_suddendeath = 0;
int manual_map = 0;
int vote_inprogress = 0;
int vote_frametime = 0;
int vote_item = 0;
int vote_yea = 0;
int vote_nay = 0;
// Frames since the library was loaded.  level.framenum stands still in a pause, and what has
// to go on then is measured with this: whoever uses a menu, and how often it is drawn.
int osp_frames = 0;
int vote_referee = 0;       // VOTED_YES or VOTED_NO if one has decided it
FILE * server_log = NULL;
char    wav_file[125] =
    "world/battle3.wav\0\0\0\0\0\0\0\0world/comp_hum3.wav\0\0\0\0\0\0world/xian1.wav\0\0\0\0\0\0\0\0\0\0makron/laf4.wav\0\0\0\0\0\0\0\0\0\0world/xian1.wav\0\0\0\0\0\0\0\0\0";
a_info_t a_info[10] = {
    {  0, "Blaster   :" },
    {  1, "Shotgun   :" },
    {  2, "S.Shotgun :" },
    {  3, "Machinegun:" },
    {  4, "Chaingun  :" },
    { 10, "Grenades  :" },
    {  5, "G.Launcher:" },
    {  6, "R.Launcher:" },
    {  7, "H.Blaster :" },
    {  8, "Railgun   :" },
};
cvar_t * qualifier_numspots;
cvar_t * max_cells;
p_acc_t p_acc[256];
p_acc_t o_acc[256];
cvar_t * allow_id;
cvar_t * time_remaining;
cvar_t * start_armortype;
cvar_t * client_hud;
char    old_scores[2048];
cvar_t * match_features;
cvar_t * max_armor;
cvar_t * start_armor;
cvar_t * runes_model;
cvar_t * hook_holdplayertime;
cvar_t * team_duelrecover;
cvar_t * match_pausetime;
cvar_t * vote_threshold;
cvar_t * console_timestamp;
cvar_t * nextlevel_click;
cvar_t * match_type;
cvar_t * bots_warmuptime;
int max_items[11];
cvar_t * team_a_score;
cvar_t * demo_referee;
cvar_t * pack_shells;
int start_items[11];
cvar_t * pack_cells;
cvar_t * runes_regen_amax;
cvar_t * vote_time;
cvar_t * client_nomove;
cvar_t * vote_carryover;
cvar_t * match_countinfo;
cvar_t * start_shells;
cvar_t * client_protect;
int pack_spawn;
cvar_t * runes_perplayer;
cvar_t * vote_bots_max;
cvar_t * referee_password;
cvar_t * team_a_hookcolor;
cvar_t * max_grenades;
cvar_t * vote_enable_hook;
cvar_t * vote_enable_map;
cvar_t * power_armor_screen;
cvar_t * team_overtime_time;
cvar_t * max_rockets;
cvar_t * vote_enable_time;
cvar_t * team_b_name;
cvar_t * bots_autoload;
cvar_t * hook_enable;
cvar_t * map_halt;
cvar_t * osp_game;
cvar_t * runes_vampire_max;
int item_settings;
cvar_t * vote_config_default;
cvar_t * runes_enable;
cvar_t * demo_tag;
cvar_t * pack_slugs;
cvar_t * runes_vampire;
cvar_t * pack_health;
cvar_t * flood_msgs;
cvar_t * pack_grenades;
cvar_t * client_botdetect;
cvar_t * runes_strength;
cvar_t * team_b_score;
cvar_t * team_a_skin;
cvar_t * hook_pullspeed;
cvar_t * resp_delay;
cvar_t * max_health;
cvar_t * match_mode;
char    conf_file[2048];
int p_order[MAX_CLIENTS];   // the waiting line of 1v1, see OSP_1v1AllowJoin
int p_ordered;
int p_claim[2];
cvar_t * team_idteam;
cvar_t * bots_botfile;
cvar_t * fast_maxpbound;
cvar_t * warmup_armor;
cvar_t * team_b_skin;
cvar_t * runes_regen_hmax;
cvar_t * hook_sky;
cvar_t * vote_countspectators;
cvar_t * pack_armor;
cvar_t * bots_noclients;
cvar_t * client_recover;
cvar_t * client_fastweap;
cvar_t * client_maxping;
cvar_t * vote_enable_bots;
cvar_t * vote_enable_toggles;
cvar_t * max_shells;
char    default_timelimit[8];
cvar_t * fast_respawn;
cvar_t * runes_min;
cvar_t * weapon_have;
cvar_t * armor_shard;
cvar_t * match_endinfo;
int start_weap[11];
cvar_t * team_nextuptime;
cvar_t * referee_enable;
char    default_hook[8];
cvar_t * client_muzzlemode;
char    default_fraglimit[8];
cvar_t * menu_maxtime;
cvar_t * power_armor_shield;
cvar_t * team_hurtself;
cvar_t * fast_minpbound;
gclient_t   saved_clients[MAX_CLIENTS];
cvar_t * match_readypercent;
cvar_t * vote_enable_config;
cvar_t * weapon_initial;
cvar_t * client_maxrate;
cvar_t * menu_timestep;
cvar_t * camera_pitch;
cvar_t * pack_rockets;
cvar_t * bots_minplayers;
cvar_t * runes_resist;
cvar_t * team_overtime_mode;
cvar_t * ffa_hurtself;
cvar_t * vote_enable;
cvar_t * armor_jacket;
cvar_t * menu_maxfrag;
cvar_t * demo_player;
cvar_t * hook_speed;
cvar_t * vote_enable_runes;
cvar_t * max_bullets;
cvar_t * team_a_name;
cvar_t * camera_depth;
cvar_t * client_highscores;
cvar_t * match_strictmode;
cvar_t * start_cells;
cvar_t * client_maxfps;
cvar_t * bots_delayload;
cvar_t * team_b_hookcolor;
cvar_t * match_countdown;
cvar_t * match_timeouts;
cvar_t * start_grenades;
cvar_t * hook_color;
cvar_t * team_maxplayers;
cvar_t * start_health;
cvar_t * start_bullets;
cvar_t * flood_waitdelay;
int initial_weap;
cvar_t * start_rockets;
cvar_t * match_prestartpercent;
cvar_t * vote_config_defaultname;
cvar_t * hook_wait;
cvar_t * client_deathweapdrop;
cvar_t * team_overtime_count;
cvar_t * runes_max;
char    reconn_player[32];
cvar_t * warmup_health;
cvar_t * hook_incdamage;
cvar_t * flood_persecond;
cvar_t * nextlevel_lazy;
cvar_t * runes_flash;
cvar_t * qualifier_forceskins;
cvar_t * numgibs;
cvar_t * armor_combat;
cvar_t * client_minping;
int pack_items[11];
cvar_t * max_slugs;
cvar_t * team_recovertime;
cvar_t * hook_initdamage;
cvar_t * client_infochange;
cvar_t * menu_fragstep;
cvar_t * team_lockskin;
cvar_t * match_latejoin;
cvar_t * damage_railgun;
cvar_t * __current_config;
cvar_t * hook_maxdamage;
char    vote_value[64];
cvar_t * qualifier_skinname;
cvar_t * armor_body;
int pack_life;
cvar_t * match_startsound;
cvar_t * match_endmusic;
cvar_t * pack_bullets;
cvar_t * start_slugs;
cvar_t * hook_holdtime;
cvar_t * team_hurtteam;
cvar_t * vote_enable_frag;
cvar_t * vote_enable_kick;

/*
==============
OSP_matchMode

match_mode picks the ruleset and only 0..3 exist.  It used to be read raw at
all three of its sites, so any other value fell through the mode chain's final
`else` and was announced as 1v1 -- on the console, and to every client and
server browser through the CVAR_SERVERINFO `match_type` -- while none of the 34
`m_mode == 3` branches ran.  4 advertised a duel and played a team game; -1
advertised a duel and played a free-for-all.

Clamp it the way this file clamps every other out-of-range cvar, and write the
clamped value back so the cvar agrees with the mode being played.  The check
belongs at each site rather than once in OSP_gameInit, because InitGame runs
once per game library load and SP_worldspawn runs per map: a live
`set match_mode 4` would otherwise reach the next map unvalidated.
==============
*/
int OSP_matchMode(void)
{
    char        buf[32];
    int         mode;

    mode = (int)match_mode->value;
    if (mode < 0 || mode > 3) {
        mode = mode < 0 ? 0 : 3;
        Q_snprintf(buf, sizeof(buf), "%d", mode);
        gi.cvar_set("match_mode", buf);
        gi.dprintf("match_mode out of range!\nSetting match_mode to: %s\n", buf);
    }

    return mode;
}

// The one place `runes_enable` becomes `rune_stat`, cap included.
//
// `rune_stat` is a CACHE of a cvar, and it had two derivations with two
// different rules -- OSP_gameInit capped the value at 0x1f, OSP_endClean did
// not.
//
// A live `runes` vote deliberately writes `rune_stat` WITHOUT rewriting
// `runes_enable`, which is why this is a function callers choose to call rather
// than something read at the point of use.
void OSP_SyncRuneState(void)
{
    rune_stat = (int)runes_enable->value;
    if (rune_stat > 0x1f)
        rune_stat = 0x1f;
}

// The player_ban and player_file that the player list was read for.
static char player_list[MAX_OSPATH + 16];

// Between two levels the server has taken another configuration: one that was
// voted for, or its default one again.  v2.75 restarted for that, and the library
// began anew.  This one stays, and begins anew in here: everything that it goes by
// is read again, from the weapons somebody starts with to the names of the logs.
// The list of maps has been read before the level a vote leads to was chosen, but
// on the way back the `exec` has run only since.
void OSP_configChanged(void)
{
    OSP_Stats_Shutdown("config change");
    sl_CloseLogFile();

    OSP_loadMaps();
    OSP_gameInit();
    sl_Logging(&gi, "OSP Tourney DM");

    BotLib_ConfigChanged();
}

// Register every cvar the mod owns and clamp the ones that have a legal range.
// Runs when the library is loaded, and again for every configuration it takes, which
// is why nothing is cleared here that outlasts a level: the last game's scores and
// accuracy, the bans, the line in 1v1.
// gamex86.dll: 10023D00..10025911
// gamei386.so: 00048254..0004AA2E
void OSP_gameInit(void)
{
    char        buf[32];
    char        list[sizeof(player_list)];
    int         i;
    cvar_t      *pfile;
    cvar_t      *pban;

    gi.cvar("sv_airaccelerate", "0", 0);
    resp_delay = gi.cvar("respawn_delay", "0", 0);
    console_timestamp = gi.cvar("console_timestamp", "0", 0);
    osp_game = gi.cvar("gamename", "OSP Tourney DM v(2.75)",
                       CVAR_SERVERINFO | CVAR_NOSET);
    nextlevel_click = gi.cvar("nextlevel_click", "15.0", 0);
    nextlevel_lazy = gi.cvar("nextlevel_default", "45.0", 0);
    numgibs = gi.cvar("numgibs", "4", 0);

    time_remaining = gi.cvar("time_remaining", "ServerInit", CVAR_SERVERINFO);
    gi.cvar_set("time_remaining", "ServerInit");

    allow_id = gi.cvar("allow_id", "1", 0);
    ffa_hurtself = gi.cvar("ffa_hurtself", "1", 0);
    damage_railgun = gi.cvar("damage_railgun", "100", 0);
    map_halt = gi.cvar("map_halt", "0", 0);

    bots_autoload = gi.cvar("bots_autoload", "0", 0);
    bots_botfile = gi.cvar("bots_botfile", "botcfg/bots.cfg", 0);
    bots_delayload = gi.cvar("bots_delayload", "0", 0);
    bots_minplayers = gi.cvar("bots_minplayers", "4", 0);
    bots_noclients = gi.cvar("bots_noclients", "0", 0);
    bots_warmuptime = gi.cvar("bots_warmuptime", "0", 0);

    match_mode = gi.cvar("match_mode", "0", 0);
    i = m_mode;
    m_mode = OSP_matchMode();
    if (m_mode != i)
        p_ordered = 0;
    p_claim[0] = 0;
    p_claim[1] = 0;
    match_type = gi.cvar("match_type", "RegularDM", CVAR_SERVERINFO);
    match_features = gi.cvar("match_info", "None", CVAR_SERVERINFO);
    match_latejoin = gi.cvar("match_latejoin", "2", 0);
    match_endinfo = gi.cvar("match_endinfo", "OSP Tourney DM v(2.75)", 0);
    match_endmusic = gi.cvar("match_endmusic", "default", 0);
    match_prestartpercent = gi.cvar("match_prestartpercent", "50", 0);
    match_readypercent = gi.cvar("match_readypercent", "100", 0);
    match_pausetime = gi.cvar("match_pausetime", "60.0", 0);
    match_timeouts = gi.cvar("match_timeouts", "3", 0);
    match_countdown = gi.cvar("match_countdown", "30", 0);
    match_countinfo = gi.cvar("match_countinfo", "1", 0);
    match_startsound = gi.cvar("match_startsound", "1", 0);
    match_strictmode = gi.cvar("match_strictmode", "0", 0);

    if ((int)match_countdown->value < 14)
        gi.cvar_set("match_countdown", "14");
    if (!m_mode)
        gi.cvar_set("match_strictmode", "0");
    who_paused = -1;

    fast_respawn = gi.cvar("fast_respawn", "1.0", 0);
    fast_minpbound = gi.cvar("fast_minpbound", "1", 0);
    fast_maxpbound = gi.cvar("fast_maxpbound", "20", 0);
    if ((int)fast_maxpbound->value < 1)
        gi.cvar_set("fast_maxpbound", "1");

    armor_jacket = gi.cvar("armor_jacket", "25 50 0.30 0.00", 0);
    armor_combat = gi.cvar("armor_combat", "50 100 0.60 0.30", 0);
    armor_body = gi.cvar("armor_body", "100 200 0.80 0.60", 0);
    armor_shard = gi.cvar("armor_shard", "2", 0);
    OSP_parseArmor();

    power_armor_screen = gi.cvar("power_armor_screen", "1.0", 0);
    power_armor_shield = gi.cvar("power_armor_shield", "2.0", 0);

    warmup_health = gi.cvar("warmup_health", "150", 0);
    warmup_armor = gi.cvar("warmup_armor", "200", 0);
    if ((int)warmup_health->value < 100)
        gi.cvar_set("warmup_health", "100");
    if ((int)warmup_armor->value < 0)
        gi.cvar_set("warmup_armor", "0");

    camera_depth = gi.cvar("camera_depth", "60.0", 0);
    camera_pitch = gi.cvar("camera_pitch", "15.0", 0);

    flood_msgs = gi.cvar("flood_msgs", "4", 0);
    flood_persecond = gi.cvar("flood_persecond", "4", 0);
    flood_waitdelay = gi.cvar("flood_waitdelay", "10", 0);

    hook_enable = gi.cvar("hook_enable", "0", 0);
    hook_color = gi.cvar("hook_color", "0xd1d1d1d1", 0);
    hook_speed = gi.cvar("hook_speed", "1600", 0);
    hook_pullspeed = gi.cvar("hook_pullspeed", "1000", 0);
    hook_initdamage = gi.cvar("hook_initdamage", "20", 0);
    hook_incdamage = gi.cvar("hook_incdamage", "1", 0);
    hook_maxdamage = gi.cvar("hook_maxdamage", "30", 0);
    hook_holdtime = gi.cvar("hook_holdtime", "7.5", 0);
    hook_holdplayertime = gi.cvar("hook_holdplayertime", "5.0", 0);
    hook_sky = gi.cvar("hook_sky", "0", 0);
    hook_wait = gi.cvar("hook_wait", "0.5", 0);

    // registers statsfile/statsname/stats_logchat/stats_logallpickups and
    // opens the log, so nothing may log before this point
    OSP_Stats_Init();

    qualifier_forceskins = gi.cvar("qualifier_forceskins", "0", 0);
    qualifier_skinname = gi.cvar("qualifier_skinname", "male/grunt", 0);
    qualifier_numspots = gi.cvar("qualifier_numspots", "0", 0);

    referee_enable = gi.cvar("referee_enable", "0", 0);
    referee_password = gi.cvar("referee_password", "", 0);

    runes_enable = gi.cvar("runes_enable", "0", 0);
    runes_min = gi.cvar("runes_min", "3", 0);
    runes_max = gi.cvar("runes_max", "12", 0);
    runes_perplayer = gi.cvar("runes_perplayer", "0.6", 0);
    runes_flash = gi.cvar("runes_flash", "1", 0);
    runes_resist = gi.cvar("runes_resist", "2.0", 0);
    runes_strength = gi.cvar("runes_strength", "2.0", 0);
    runes_regen_hmax = gi.cvar("runes_regen_hmax", "200", 0);
    runes_regen_amax = gi.cvar("runes_regen_amax", "100", 0);
    runes_vampire = gi.cvar("runes_vampire", "0.5", 0);
    runes_vampire_max = gi.cvar("runes_vampire_max", "200", 0);
    runes_model = gi.cvar("runes_model", "models/items/c_head/tris.md2", 0);

    OSP_SyncRuneState();
    if ((int)runes_min->value > (int)runes_max->value)
        gi.cvar_set("runes_max", runes_min->string);

    if (m_mode < 2)
        vote_countspectators = gi.cvar("vote_countspectators", "1", 0);
    else
        vote_countspectators = gi.cvar("vote_countspectators", "0", 0);
    vote_enable = gi.cvar("vote_enable", "1", 0);
    vote_enable_map = gi.cvar("vote_enable_map", "1", 0);
    vote_enable_config = gi.cvar("vote_enable_config", "0", 0);
    vote_enable_time = gi.cvar("vote_enable_time", "1", 0);
    vote_enable_frag = gi.cvar("vote_enable_frag", "1", 0);
    vote_enable_hook = gi.cvar("vote_enable_hook", "1", 0);
    vote_enable_runes = gi.cvar("vote_enable_runes", "0", 0);
    vote_enable_toggles = gi.cvar("vote_enable_toggles", "1", 0);
    vote_enable_kick = gi.cvar("vote_enable_kick", "1", 0);
    vote_enable_bots = gi.cvar("vote_enable_bots", "0", 0);
    vote_bots_max = gi.cvar("vote_bots_max", "8", 0);
    vote_time = gi.cvar("vote_time", "45", 0);
    vote_threshold = gi.cvar("vote_threshold", "51", 0);
    vote_carryover = gi.cvar("vote_carryover", "1", 0);
    vote_config_default = gi.cvar("vote_config_default", "0", 0);
    vote_config_defaultname = gi.cvar("vote_config_defaultname", "default", 0);
    // v2.75 set it to "default" here, and so could never go back from a configuration
    // that it had restarted for.  ShutdownGame does that now, unless the restart is
    // part of the vote.
    __current_config = gi.cvar("__current_config", "default", 0);
    if (!(int)vote_enable_config->value &&
        !strcmp(__current_config->string, "default")) {
        gi.cvar_set("vote_config_default", "0");
        gi.cvar_set("vote_config_defaultname", "default");
    }

    menu_maxtime = gi.cvar("menu_maxtime", "120", 0);
    menu_timestep = gi.cvar("menu_timestep", "5", 0);
    menu_maxfrag = gi.cvar("menu_maxfrag", "100", 0);
    menu_fragstep = gi.cvar("menu_fragstep", "5", 0);

    demo_referee = gi.cvar("demo_referee", "0", 0);
    demo_player = gi.cvar("demo_player", "0", 0);
    demo_tag = gi.cvar("demo_tag", "tourney_tag", 0);

    team_duelrecover = gi.cvar("team_duelrecover", "0", 0);
    team_hurtteam = gi.cvar("team_hurtteam", "1", 0);
    team_hurtself = gi.cvar("team_hurtself", "1", 0);
    team_idteam = gi.cvar("team_idteam", "1", 0);
    team_lockskin = gi.cvar("team_lockskin", "0", 0);
    if (m_mode == 3)
        team_maxplayers = gi.cvar("team_maxplayers", "1", 0);
    else
        team_maxplayers = gi.cvar("team_maxplayers", "4", 0);
    team_nextuptime = gi.cvar("team_nextuptime", "45", 0);
    team_overtime_mode = gi.cvar("team_overtime_mode", "1", 0);
    team_overtime_time = gi.cvar("team_overtime_time", "1", 0);
    team_overtime_count = gi.cvar("team_overtime_count", "1", 0);
    team_recovertime = gi.cvar("team_recovertime", "0.0", 0);
    reconn_player[0] = 0;
    reconn_index = 2;

    client_botdetect = gi.cvar("client_botdetect", "1", 0);
    bot_watch = (int)client_botdetect->value;
    client_deathweapdrop = gi.cvar("client_deathweapdrop", "1", 0);
    client_fastweap = gi.cvar("client_fastweap", "0", 0);
    client_highscores = gi.cvar("client_highscores", "1", 0);
    client_hud = gi.cvar("client_hud", "0", 0);
    client_infochange = gi.cvar("client_infochange", "4", 0);
    client_maxfps = gi.cvar("client_maxfps", "0", 0);
    if ((int)client_maxfps->value)
        client_maxframes = (int)(1000.0f / client_maxfps->value);
    else
        client_maxframes = 0;
    client_minping = gi.cvar("client_minping", "0", 0);
    client_maxping = gi.cvar("client_maxping", "0", 0);
    client_maxrate = gi.cvar("client_maxrate", "0", 0);
    client_muzzlemode = gi.cvar("client_muzzlemode", "0", 0);
    client_protect = gi.cvar("client_protect", "0", 0);
    if (m_mode)
        gi.cvar_set("client_protect", "0");
    client_recover = gi.cvar("client_recover", "0", 0);
    client_nomove = gi.cvar("client_nomove", "90", 0);

    // The two server-browser score cells: only team play publishes numbers.
    if (m_mode == 2) {
        team_a_score = gi.cvar("Score_A", "Disabled", CVAR_SERVERINFO);
        team_b_score = gi.cvar("Score_B", "Disabled", CVAR_SERVERINFO);
    } else {
        team_a_score = gi.cvar("Score_A", "", 0);
        team_b_score = gi.cvar("Score_B", "", 0);
        gi.cvar_set("Score_A", "");
        gi.cvar_set("Score_B", "");
    }

    OSP_initWeapItem();

    team_a_hookcolor = gi.cvar("team_a_hookcolor", "0xf2f2f2f2", 0);
    Q_strlcpy((char *)teams[0].osp_m0c0, team_a_hookcolor->string,
              sizeof(teams[0].osp_m0c0));
    team_a_skin = gi.cvar("team_a_skin", "female/athena", 0);
    Q_strlcpy(teams[0].skin, team_a_skin->string, sizeof(teams[0].skin));
    team_a_name = gi.cvar("team_a_name", "Hometeam", 0);
    // 16, not sizeof: a team name is drawn in a 15-column status bar cell
    Q_strlcpy(teams[0].netname, team_a_name->string, 16);
    Q_strlcpy(teams[0].greenname, team_a_name->string, 16);
    for (i = 0; i < strlen(teams[0].greenname); i++)
        teams[0].greenname[i] += 128;

    team_b_hookcolor = gi.cvar("team_b_hookcolor", "0xd1d1d1d1", 0);
    Q_strlcpy((char *)teams[1].osp_m0c0, team_b_hookcolor->string,
              sizeof(teams[1].osp_m0c0));
    team_b_skin = gi.cvar("team_b_skin", "male/sniper", 0);
    Q_strlcpy(teams[1].skin, team_b_skin->string, sizeof(teams[1].skin));
    team_b_name = gi.cvar("team_b_name", "Visitors", 0);
    Q_strlcpy(teams[1].netname, team_b_name->string, 16);
    Q_strlcpy(teams[1].greenname, team_b_name->string, 16);
    for (i = 0; i < strlen(teams[1].greenname); i++)
        teams[1].greenname[i] += 128;

    // 1v1 is two teams of one, whatever the server asked for.
    //
    // *** FORCED PER MAP, NOT WRITE-PROTECTED FOR EVER. ***
    //
    // v2.75 re-gets this cvar with CVAR_NOSET here, and a cvar system ORs new
    // flags onto an existing cvar and never clears them -- Q2PRO's Cvar_Get and
    // Yamagi's both, `var->flags |= flags` -- so ONE `match_mode 3` map made
    // `team_maxplayers` unwritable for the life of the SERVER PROCESS.
    // `gi.cvar_set` is the user-level set on both engines and refuses a
    // CVAR_NOSET write ("may be set from command line only" / "is write
    // protected"), so after a single 1v1 map:
    //
    //   * a later TeamPlay map read 1 and could not be told otherwise, making
    //     every team match on that server a 1v1 -- and `bl_spawn.c`'s bot fill
    //     target follows it at 2 * team_maxplayers;
    //   * the OPERATOR could not set it either, from console or from a config,
    //     which is exactly what a `vote config` transition tries to do;
    //   * and the clamp below could not fire, so it ANNOUNCED a change that
    //     had been refused.
    //
    // There is no way to take a flag back off a cvar from a game library, so
    // the flag cannot be scoped to the mode that wants it.  The enforcement
    // moves to the VALUE instead, forced on every map load -- which is where
    // `m_mode` is decided anyway, a few lines above.  `cvar_forceset` is in the
    // classic game_import_t, so this is the same call on every engine that can
    // load this library at all.
    //
    // ONE DEVIATION FROM 1999, deliberately: an operator who writes
    // `team_maxplayers` in the middle of a 1v1 map is no longer refused, and
    // the value stands until the next map load forces it back to 1.  That is
    // the price of not poisoning the cvar, and it is the smaller of the two.
    if (m_mode > 1) {
        if (m_mode == 3) {
            gi.cvar_forceset("team_maxplayers", "1");
            gi.dprintf("1V1 Mode: setting teams' maxplayers to 1.\n");
        }

        // Also forceset: this is the game enforcing a bound the client slots
        // make necessary, not a user request, and it must not be refusable.
        if ((int)team_maxplayers->value * 2 > (int)game.maxclients) {
            Q_snprintf(buf, sizeof(buf), "%d", (int)game.maxclients / 2);
            gi.cvar_forceset("team_maxplayers", buf);
            gi.dprintf("team_maxplayers too high!\nSetting maxplayers to: %s\n",
                       buf);
        }

        for (i = 0; i < 2; i++) {
            teams[i].osp_m11c = (int)team_hurtteam->value;
            teams[i].osp_m120 = (int)team_hurtself->value;
            teams[i].osp_m124 = 0;
            teams[i].joincode[0] = 0;
        }

        gi.dprintf("Team A name: %s\n", teams[0].netname);
        gi.dprintf("Team B name: %s\n", teams[1].netname);

        if (m_mode == 2) {
            gi.cvar_set("Score_A", "WARMUP");
            gi.cvar_set("Score_B", "WARMUP");
        }

        if ((int)team_overtime_mode->value > 1 &&
            (int)team_overtime_time->value < 1)
            gi.cvar_set("team_overtime_time", "1");

        if ((int)team_overtime_mode->value == 0)
            gi.dprintf("Overtime mode: NONE (match can end in a tie).\n");
        else if ((int)team_overtime_mode->value == 1)
            gi.dprintf("Overtime mode: Sudden Death (first death decides).\n");
        else if ((int)team_overtime_mode->value == 2) {
            if ((int)team_overtime_time->value == 1)
                gi.dprintf("Overtime mode: Timed round (1 minute) [until winner].\n");
            else
                gi.dprintf("Overtime mode: Timed round (%d minutes) [until winner].\n",
                           (int)team_overtime_time->value);
        } else {
            if ((int)team_overtime_count->value < 1)
                gi.cvar_set("team_overtime_count", "1");
            if ((int)team_overtime_time->value == 1)
                gi.dprintf("Overtime mode: %d timed rounds (1 minute), before sudden death.\n",
                           (int)team_overtime_count->value);
            else
                gi.dprintf("Overtime mode: %d timed rounds (%d minutes), before sudden death.\n",
                           (int)team_overtime_count->value,
                           (int)team_overtime_time->value);
        }
    }

    // The per-map high score table is FFA-only and needs a limit to measure
    // against; anything else turns it off.
    if (m_mode > 1 || !(int)client_highscores->value ||
        (!(int)timelimit->value && !(int)fraglimit->value)) {
        gi.dprintf("High score tracking disabled!\n");
        gi.cvar_set("client_highscores", "0");
    } else
        gi.dprintf("Client high scoring enabled!\n");

    if (match_pausetime->value > 99.0f)
        gi.cvar_set("match_pausetime", "99.0");
    if (match_pausetime->value < 10.0f)
        gi.cvar_set("match_pausetime", "10.0");
    if ((int)match_timeouts->value > 20)
        gi.cvar_set("match_timeouts", "20");
    if (camera_depth->value < 0.0f)
        gi.cvar_set("camera_depth", "0.0");
    if (camera_pitch->value > 45.0f)
        gi.cvar_set("camera_pitch", "45.0");
    if (camera_pitch->value < 0.0f)
        gi.cvar_set("camera_pitch", "0.0");
    if ((int)damage_railgun->value < 1)
        gi.cvar_set("damage_railgun", "1");
    if ((int)match_readypercent->value < 1)
        gi.cvar_set("match_readypercent", "1");
    if ((int)match_readypercent->value > 100)
        gi.cvar_set("match_readypercent", "100");
    if ((int)qualifier_numspots->value < 0)
        gi.cvar_set("qualifier_numspots", "0");

    if (!m_mode) {
        sync_stat = 8;
        sync_frame = 0;
        gi.cvar_set("qualifier_numspots", "0");
        gi.cvar_set("match_type", "RegularDM");
        gi.dprintf("Mode: *** REGULAR DEATHMATCH ***\n");
    } else if (m_mode == 1) {
        sync_stat = 0;
        if (!(int)qualifier_numspots->value)
            gi.cvar_set("qualifier_numspots", "1");
        gi.cvar_set("match_type", "QualifierDM");
        gi.dprintf("Mode: *** DM QUALIFIER ***\n");
        gi.dprintf("Number of qualifiers per match: %d\n",
                   (int)qualifier_numspots->value);
    } else if (m_mode == 2) {
        sync_stat = 0;
        gi.cvar_set("match_type", "TeamPlay");
        gi.dprintf("Mode: *** DM TEAM-PLAY MODE ***\n");
    } else if (m_mode == 3) {
        sync_stat = 0;
        gi.cvar_set("match_type", "1-vs-1");
        gi.dprintf("Mode: *** DM 1V1 MODE ***\n");
    }

    if ((int)map_halt->value) {
        gi.cvar_set("nextlevel_click", "0");
        gi.cvar_set("nextlevel_default", "0");
        gi.dprintf("Game will halt at end of level!\n");
    }

    if ((int)vote_enable->value) {
        gi.dprintf("\nClient voting enabled!\n");
        if ((int)vote_time->value < 30)
            gi.cvar_set("vote_time", "30");
        if ((int)vote_threshold->value < 10)
            gi.cvar_set("vote_threshold", "10");
        gi.dprintf("Proposal time: %ds, Threshold: %d%%\n\n",
                   (int)vote_time->value, (int)vote_threshold->value);

        if ((int)menu_maxtime->value < 0)
            gi.cvar_set("menu_maxtime", "0");
        else if ((int)menu_maxtime->value > 960)
            gi.cvar_set("menu_maxtime", "960");
        if ((int)menu_timestep->value < 1)
            gi.cvar_set("menu_timestep", "1");
        else if ((int)menu_timestep->value > (int)menu_maxtime->value)
            gi.cvar_set("menu_timestep", menu_maxtime->string);

        if ((int)menu_maxfrag->value < 0)
            gi.cvar_set("menu_maxfrag", "0");
        else if ((int)menu_maxfrag->value > 999)
            gi.cvar_set("menu_maxfrag", "999");
        if ((int)menu_fragstep->value < 1)
            gi.cvar_set("menu_fragstep", "1");
        else if ((int)menu_fragstep->value > (int)menu_maxfrag->value)
            gi.cvar_set("menu_fragstep", menu_maxfrag->string);
    } else
        gi.dprintf("\nClient voting DISABLED!\n\n");

    // What OSP_endClean goes back to after a vote, unless vote_carryover is on.
    Q_strlcpy(default_timelimit, timelimit->string, sizeof(default_timelimit));
    Q_strlcpy(default_fraglimit, fraglimit->string, sizeof(default_fraglimit));
    Q_strlcpy(default_hook, hook_enable->string, sizeof(default_hook));

    item_settings = OSP_checkItems();

    // A referee's bans are nowhere but in the list, so it is only read again for a
    // configuration that has another one, or another use for it.
    pfile = gi.cvar("player_file", "players.txt", 0);
    pban = gi.cvar("player_ban", "0", 0);
    Q_snprintf(list, sizeof(list), "%d %s", (int)pban->value, pfile->string);
    if (strcmp(list, player_list)) {
        Q_strlcpy(player_list, list, sizeof(player_list));
        OSP_loadPlayers(pfile->string);
    }

    if ((int)vote_enable_config->value)
        OSP_configLoad();

    OSP_setupAdminLog();

    bots_delaytime = (int)bots_delayload->value * 125 + 15;
    bots_loadstat = (int)bots_autoload->value;

    if (m_mode == 3 && (int)bots_autoload->value == 2 &&
        (int)bots_minplayers->value >= 1)
        gi.cvar_set("bots_minplayers", "0");

    OSP_setFeatures();

    gi.dprintf("%s\n", "OSP Tourney DM v(2.75)");
    gi.dprintf("%s\n", "29 Mar 00");
    gi.dprintf("%s\n", "rhea@OrangeSmoothie.org");
}

// What belongs to one level and is over with it: the clock, a running vote, the scores
// of the teams, who was there.  A level that comes to its end does this in OSP_endClean.
// But v2.75 did it nowhere else, and somebody who types `gamemap` at the console ends
// one without that, so SpawnEntities does it for every level that begins.
void OSP_levelReset(void)
{
    int         i;

    if (m_mode)
        sync_stat = 0;
    else
        sync_stat = 8;

    sync_time = 0;
    sync_frame = 0;
    start_count = 0;
    active_clients = 0;
    connected_clients = 0;
    EnitityListClean();

    time_update = 0;
    time_blink = 0;
    blink_on_count = 9;
    blink_off_count = 0;
    match_paused = 0;       // v2.75 began the next level in the pause
    who_paused = -1;
    end_timeout = -1;
    frag_offset = 0;
    overtime_timer = 0;
    ot_count = 0;
    start_suddendeath = 0;
    OSP_clearVotes();
    vote_frametime = 0;
    // Everybody gets a new number once they have loaded the level, beginning with 0, and
    // the ones from the last level are in nobody's way.
    maxconn_clients = 0;
    for (i = 0; i < game.maxclients; i++)
        game.clients[i].resp.clientid = -1;
    OSP_clearClients();
    reconn_player[0] = 0;
    reconn_index = 2;
    p_claim[0] = 0;
    p_claim[1] = 0;

    if (m_mode > 1)
        OSP_teamReset();
}

// gamex86.dll: 10025911..10025B56
// gamei386.so: 0004AA30..0004ACFA
void OSP_endClean(void)
{
    edict_t     *ent;
    int         i;
    int         clientid;

    if (!(int)vote_carryover->value && manual_map != 2) {
        gi.cvar_set("timelimit", default_timelimit);
        gi.cvar_set("fraglimit", default_fraglimit);
        gi.cvar_set("hook_enable", default_hook);
        // Through the helper, so this arm gets the 0x1f cap it never had: a
        // `runes_enable 255` read 0x1f at InitGame and 255 here.
        OSP_SyncRuneState();
    }

    // Snapshot each player's accuracy for the end-of-match report before the
    // live table is reused, and while they still have their numbers.  What is left
    // of the match before goes first: `oldstats` went on listing everybody who had
    // ever been there, under numbers that nobody had got since.
    memset(o_acc, 0, sizeof(o_acc));
    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client ||
            ent->client->resp.entered != ENTERED_ENTERED)
            continue;

        clientid = ent->client->resp.clientid;
        if (clientid < 0 || clientid >= q_countof(p_acc))
            continue;

        memcpy(&o_acc[clientid], &p_acc[clientid], sizeof(p_acc_t));
    }

    OSP_levelReset();
    manual_map = 0;
    bots_votedin = 0;
    old_botcount = -1;
}

// Register the loadout cvars and fold them into the four int tables the rest
// of the mod reads: initial_weap (the weapon a player spawns holding),
// start_weap (a have/have-not flag per weapon, slot 0 always 1 for the
// blaster), start_items, max_items and pack_items.  weapon_initial is a
// bitmask where the HIGHEST set bit wins, which is why the ten tests are
// separate ifs rather than an else chain.
// gamex86.dll: 10025B56..10026208
// gamei386.so: 0004ACFC..0004B64B
void OSP_initWeapItem(void)
{
    int     initial;
    unsigned int    have;

    weapon_initial = gi.cvar("weapon_initial", "0", 0);
    weapon_have = gi.cvar("weapon_have", "0", 0);
    start_shells = gi.cvar("start_shells", "0", 0);
    start_bullets = gi.cvar("start_bullets", "0", 0);
    start_cells = gi.cvar("start_cells", "0", 0);
    start_grenades = gi.cvar("start_grenades", "0", 0);
    start_rockets = gi.cvar("start_rockets", "0", 0);
    start_slugs = gi.cvar("start_slugs", "0", 0);
    start_health = gi.cvar("start_health", "100", 0);
    start_armor = gi.cvar("start_armor", "0", 0);
    start_armortype = gi.cvar("start_armortype", "0", 0);
    max_shells = gi.cvar("max_shells", "100", 0);
    max_bullets = gi.cvar("max_bullets", "200", 0);
    max_cells = gi.cvar("max_cells", "200", 0);
    max_grenades = gi.cvar("max_grenades", "50", 0);
    max_rockets = gi.cvar("max_rockets", "50", 0);
    max_slugs = gi.cvar("max_slugs", "50", 0);
    max_armor = gi.cvar("max_armor", "200", 0);
    max_health = gi.cvar("max_health", "100", 0);
    pack_shells = gi.cvar("pack_shells", "200", 0);
    pack_bullets = gi.cvar("pack_bullets", "300", 0);
    pack_cells = gi.cvar("pack_cells", "300", 0);
    pack_grenades = gi.cvar("pack_grenades", "100", 0);
    pack_rockets = gi.cvar("pack_rockets", "100", 0);
    pack_slugs = gi.cvar("pack_slugs", "100", 0);
    pack_armor = gi.cvar("pack_armor", "250", 0);
    pack_health = gi.cvar("pack_health", "100", 0);

    initial = (int)weapon_initial->value;
    have = (int)weapon_have->value;

    initial_weap = 7;
    if (initial & 0x1)
        initial_weap = 8;
    if (initial & 0x2)
        initial_weap = 9;
    if (initial & 0x4)
        initial_weap = 10;
    if (initial & 0x8)
        initial_weap = 11;
    if (initial & 0x10)
        initial_weap = 12;
    if (initial & 0x20)
        initial_weap = 13;
    if (initial & 0x40)
        initial_weap = 14;
    if (initial & 0x80)
        initial_weap = 15;
    if (initial & 0x100)
        initial_weap = 16;
    if (initial & 0x200)
        initial_weap = 17;

    start_weap[0] = 1;
    start_weap[1] = (have & 0x1) != 0;
    start_weap[2] = (have & 0x2) != 0;
    start_weap[3] = (have & 0x4) != 0;
    start_weap[4] = (have & 0x8) != 0;
    start_weap[5] = (have & 0x10) != 0;
    start_weap[6] = (have & 0x20) != 0;
    start_weap[7] = (have & 0x40) != 0;
    start_weap[8] = (have & 0x80) != 0;
    start_weap[9] = (have & 0x100) != 0;
    start_weap[10] = (have & 0x200) != 0;

    start_items[0] = (int)start_shells->value;
    start_items[1] = (int)start_bullets->value;
    start_items[2] = (int)start_cells->value;
    start_items[3] = (int)start_grenades->value;
    start_items[4] = (int)start_rockets->value;
    start_items[5] = (int)start_slugs->value;
    start_items[7] = (int)start_health->value;
    start_items[10] = 0;
    start_items[9] = 0;
    start_items[8] = 0;

    if ((int)start_armortype->value == 2)
        start_items[10] = (int)start_armor->value;
    else if ((int)start_armortype->value == 1)
        start_items[9] = (int)start_armor->value;
    else
        start_items[8] = (int)start_armor->value;

    max_items[0] = (int)max_shells->value;
    max_items[1] = (int)max_bullets->value;
    max_items[2] = (int)max_cells->value;
    max_items[3] = (int)max_grenades->value;
    max_items[4] = (int)max_rockets->value;
    max_items[5] = (int)max_slugs->value;
    max_items[6] = (int)max_armor->value;
    max_items[7] = (int)max_health->value;

    pack_items[0] = (int)pack_shells->value;
    pack_items[1] = (int)pack_bullets->value;
    pack_items[2] = (int)pack_cells->value;
    pack_items[3] = (int)pack_grenades->value;
    pack_items[4] = (int)pack_rockets->value;
    pack_items[5] = (int)pack_slugs->value;
    pack_items[6] = (int)pack_armor->value;
    pack_items[7] = (int)pack_health->value;
}

// The warmup loadout: every weapon except the BFG, full ammo, body armour to
// taste and the railgun in hand.
// gamex86.dll: 10026208..10026562
// gamei386.so: 0004B64C..0004B9AE
void OSP_seedPlayer(gclient_t *client)
{
    edict_t     *p;
    int         t;
    int         ready;

    if (sync_stat <= 1) {
        if (sync_stat == 1) {
            client->pers.inventory[initial_weap] = 0;
            client->pers.selected_item = 7;
            client->pers.weapon = &itemlist[7];
            return;
        }

        ready = 0;
        for (t = 1; t <= game.maxclients; t++) {
            p = g_edicts + t;
            if (!p->inuse || !p->client ||
                p->client->resp.entered != ENTERED_ENTERED)
                continue;
            if (!p->client->resp.osp_r20c)
                ready++;
        }

        if (ready <= active_clients *
            (100 - (int)match_prestartpercent->value) / 100) {
            client->pers.inventory[initial_weap] = 0;
            client->pers.selected_item = 7;
            client->pers.weapon = &itemlist[7];
            return;
        }
    }

    client->pers.inventory[7] = start_weap[0];
    client->pers.inventory[8] = start_weap[1];
    client->pers.inventory[9] = start_weap[2];
    client->pers.inventory[10] = start_weap[3];
    client->pers.inventory[11] = start_weap[4];
    client->pers.inventory[12] = start_weap[5];
    client->pers.inventory[13] = start_weap[6];
    client->pers.inventory[14] = start_weap[7];
    client->pers.inventory[15] = start_weap[8];
    client->pers.inventory[16] = start_weap[9];
    client->pers.inventory[17] = start_weap[10];

    client->pers.inventory[1] = start_items[10];
    client->pers.inventory[2] = start_items[9];
    client->pers.inventory[3] = start_items[8];
    client->pers.inventory[18] = start_items[0];
    client->pers.inventory[19] = start_items[1];
    client->pers.inventory[20] = start_items[2];
    client->pers.inventory[12] = start_items[3];
    client->pers.inventory[21] = start_items[4];
    client->pers.inventory[22] = start_items[5];

    client->pers.max_shells = max_items[0];
    client->pers.max_bullets = max_items[1];
    client->pers.max_cells = max_items[2];
    client->pers.max_grenades = max_items[3];
    client->pers.max_rockets = max_items[4];
    client->pers.max_slugs = max_items[5];

    client->pers.health = start_items[7];
    client->pers.max_health = max_items[7];

    client->pers.inventory[initial_weap] = 1;
    client->pers.selected_item = initial_weap;
    client->pers.weapon = &itemlist[initial_weap];

    // client_protect seconds of spawn protection, but only in plain DM, only
    // for a player actually in the game, and only if they spawn with the
    // blaster (item 7) -- i.e. not on a weapons-start server.
    if ((int)client_protect->value && client->resp.entered == ENTERED_ENTERED &&
        m_mode == 0 && initial_weap == 7)
        client->resp.osp_r23c = level.framenum +
                                (int)client_protect->value * 10;
    else
        client->resp.osp_r23c = 0;
}

// gamex86.dll: 10026562..100265E5
// gamei386.so: 0004B9B0..0004BA45
void OSP_packPlayer(edict_t *ent)
{
    ent->client->pers.max_shells = pack_items[0];
    ent->client->pers.max_bullets = pack_items[1];
    ent->client->pers.max_cells = pack_items[2];
    ent->client->pers.max_grenades = pack_items[3];
    ent->client->pers.max_rockets = pack_items[4];
    ent->client->pers.max_slugs = pack_items[5];
    ent->client->pers.max_health = pack_items[7];
}

// Append a short tag for every allow_* cvar that is switched off to whatever
// the caller has already built in buf.  The length is taken before the run and
// compared after, so " NONE" goes on only when nothing was appended.
//
// The cvar locals here and in the other four functions that walk the items
// (OSP_disableItems, OSP_checkItems, OSP_changeItems and OSP_listItems) have the
// <INVENTED NAMES> they have on main, where they reproduce real's stack frames.
// Read a_ as "allow", then the item: a_g is grenades, a_c cells, a_AP the ammo
// pack.
// gamex86.dll: 100265E5..10026930
// gamei386.so: 0004BA48..0004BEB5
// Appends to whatever the caller has already built, in the 512 bytes that
// OSP_setShowParams has for a line: the whole run is under 60 characters.
#define OSP_DISABLED_ITEMS_MAX  512

void OSP_listDisabledItems(char *buf)
{
    int     len;
    cvar_t  *a_sg;
    cvar_t  *a_ssg;
    cvar_t  *a_mg;
    cvar_t  *a_cg;
    cvar_t  *a_gl;
    cvar_t  *a_rl;
    cvar_t  *a_hb;
    cvar_t  *a_rg;
    cvar_t  *a_bfg;
    cvar_t  *a_g;
    cvar_t  *a_pscreen;
    cvar_t  *a_pshield;
    cvar_t  *a_Quad;
    cvar_t  *a_invul;

    a_sg = gi.cvar("allow_shotgun", "1", 0);
    a_ssg = gi.cvar("allow_supershotgun", "1", 0);
    a_mg = gi.cvar("allow_machinegun", "1", 0);
    a_cg = gi.cvar("allow_chaingun", "1", 0);
    a_gl = gi.cvar("allow_grenadelauncher", "1", 0);
    a_rl = gi.cvar("allow_rocketlauncher", "1", 0);
    a_hb = gi.cvar("allow_hyperblaster", "1", 0);
    a_rg = gi.cvar("allow_railgun", "1", 0);
    a_bfg = gi.cvar("allow_bfg", "1", 0);
    a_g = gi.cvar("allow_ammo_grenades", "1", 0);
    a_pscreen = gi.cvar("allow_item_powerscreen", "1", 0);
    a_pshield = gi.cvar("allow_item_powershield", "1", 0);
    a_Quad = gi.cvar("allow_item_quad", "1", 0);
    a_invul = gi.cvar("allow_item_invul", "1", 0);

    len = strlen(buf);

    if (!(int)a_sg->value)
        Q_strlcat(buf, " S", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_ssg->value)
        Q_strlcat(buf, " SS", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_mg->value)
        Q_strlcat(buf, " MG", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_cg->value)
        Q_strlcat(buf, " CG", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_gl->value)
        Q_strlcat(buf, " GL", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_rl->value)
        Q_strlcat(buf, " RL", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_hb->value)
        Q_strlcat(buf, " HB", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_rg->value)
        Q_strlcat(buf, " RG", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_bfg->value)
        Q_strlcat(buf, " BFG", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_g->value)
        Q_strlcat(buf, " G", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_pscreen->value)
        Q_strlcat(buf, " P.Screen", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_pshield->value)
        Q_strlcat(buf, " P.Shield", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_Quad->value)
        Q_strlcat(buf, " Quad", OSP_DISABLED_ITEMS_MAX);
    if (!(int)a_invul->value)
        Q_strlcat(buf, " Invul", OSP_DISABLED_ITEMS_MAX);

    if (len == strlen(buf))
        Q_strlcat(buf, " NONE", OSP_DISABLED_ITEMS_MAX);
}

// gamex86.dll: 10026930..1002697D
// gamei386.so: 0004BEB8..0004BF1A
void OSP_clientConfigString(edict_t *ent, short index, const char *string)
{
    if (!(ent->flags & FL_OSP_NOCMD)) {
        gi.WriteByte(svc_configstring);
        gi.WriteShort(index);
        gi.WriteString(string);
        gi.unicast(ent, true);
    }
}

// gamex86.dll: 1002697D..10026A14
// gamei386.so: 0004BF1C..0004BFAD
void OSP_clearStats(edict_t *ent)
{
    if (m_mode < 2) {
        ent->client->ps.stats[18] = 0;
        ent->client->ps.stats[19] = 0;
        ent->client->ps.stats[20] = 0;
    } else {
        ent->client->ps.stats[18] = 0;
        ent->client->ps.stats[19] = 0;
        ent->client->ps.stats[20] = 0;
        ent->client->ps.stats[21] = 0;
    }
    ent->client->ps.stats[17] = 0;
    ent->client->ps.stats[16] = 0;
}

// gamex86.dll: 10026A14..10026ADF
// gamei386.so: 0004BFB0..0004C071
void OSP_restartStats(edict_t *ent)
{
    if (sync_stat > 0)
        ent->client->ps.stats[17] = CS_OSP_CLOCK;
    else
        ent->client->ps.stats[17] = 0;

    if (m_mode < 2) {
        ent->client->ps.stats[18] = CS_OSP_STATUS_DM;
        ent->client->ps.stats[19] = CS_OSP_BEHIND;
        if (sync_stat < 4 || ent->client->resp.entered == 2)
            ent->client->ps.stats[20] = 0;
        else
            ent->client->ps.stats[20] = CS_OSP_RANK;
    } else {
        ent->client->ps.stats[18] = CS_OSP_TEAM(0);
        ent->client->ps.stats[19] = CS_OSP_SCORE(0);
        ent->client->ps.stats[20] = CS_OSP_TEAM(1);
        ent->client->ps.stats[21] = CS_OSP_SCORE(1);
    }
}

// Rank every player in the game by score and stamp each one's place into
// resp.osp_r208, plus the score they are chasing into resp.osp_r0a8.  An
// insertion sort into two parallel arrays; the two tie-breaks after score are
// resp.osp_r014 and resp.osp_r2c0, both LOWER-is-better.
// gamex86.dll: 10026ADF..10026DDD
// gamei386.so: 0004C074..0004C378
void OSP_setStats(edict_t *ent)
{
    char        num[16];
    char        buf[16];
    gclient_t   *cl;

    cl = ent->client;

    if ((level.framenum - cl->resp.osp_r0ac) / 10 > 9.5f &&
        !cl->inmenu) {
        if (cl->resp.osp_r24c != 0 && cl->resp.osp_r24c != 1 &&
            cl->resp.osp_r24c != 8) {
            cl->resp.osp_r24c = 0;
            if (cl->showscores == 1)
                cl->showscores = 0;
        }
    } else if (!cl->resp.osp_r24c && !cl->showscores &&
               !cl->inmenu) {
        cl->resp.osp_r24c = 2;
        cl->showscores = 1;
        DeathmatchScoreboardMessage(ent, ent->enemy);
        gi.unicast(ent, false);
    }

    // The ID overlay is refreshed on every fourth frame.
    if (!(level.framenum & 3)) {
        if (cl->resp.osp_r204 || cl->resp.entered == 2 ||
            (m_mode == 2 && (int)team_idteam->value)) {
            if (cl->resp.entered != 16)
                cl->ps.stats[16] = OSP_setID(ent);
        }
    }

    if (!(level.framenum & 1) && sync_stat > 2) {
        OSP_checkAnnounce(ent);

        if (m_mode > 1)
            return;

        OSP_showFrags(ent);

        // The "rank/total" cell, sent only when either half has changed.
        if (cl->resp.entered == ENTERED_ENTERED) {
            if (cl->resp.osp_r208 != cl->resp.osp_r09c ||
                cl->resp.osp_r090 != active_clients) {
                Q_snprintf(num, sizeof(num), "%i/%i", cl->resp.osp_r208,
                        active_clients);
                Q_snprintf(buf, sizeof(buf), "%5s", num);
                OSP_clientConfigString(ent, CS_OSP_RANK, buf);
                cl->resp.osp_r09c = cl->resp.osp_r208;
                cl->resp.osp_r090 = active_clients;
            }
        } else {
            if (cl->chase_target) {
                if (cl->chase_target->client->resp.osp_r208 !=
                    cl->resp.osp_r09c ||
                    cl->resp.osp_r090 != active_clients) {
                    Q_snprintf(num, sizeof(num), "%i/%i",
                               cl->chase_target->client->resp.osp_r208,
                               active_clients);
                    Q_snprintf(buf, sizeof(buf), "%5s", num);
                    OSP_clientConfigString(ent, CS_OSP_RANK, buf);
                    cl->resp.osp_r09c =
                        cl->chase_target->client->resp.osp_r208;
                    cl->resp.osp_r090 = active_clients;
                }
            }
        }
    }
}

// gamex86.dll: 10026DDD..100271AC
// gamei386.so: 0004C378..0004C796
void OSP_DoRankSort(void)
{
    int         idx[256];
    int         score[256];
    edict_t     *p;
    int         i;
    int         j;
    int         k;
    int         curscore;
    int         count;

    count = 0;
    if (sync_stat < 4) {
        gi.configstring(CS_OSP_BEHIND, " ");
        return;
    }

    for (i = 0; i < game.maxclients; i++) {
        p = g_edicts + i + 1;
        if (!p->inuse || !p->client ||
            p->client->resp.entered != ENTERED_ENTERED)
            continue;

        curscore = game.clients[i].resp.score;

        for (j = 0; j < count; j++) {
            if (curscore > score[j])
                break;
            if (curscore == score[j]) {
                if (game.clients[i].resp.osp_r014 <
                    game.clients[idx[j]].resp.osp_r014)
                    break;
                if (game.clients[i].resp.osp_r014 ==
                    game.clients[idx[j]].resp.osp_r014) {
                    if (game.clients[i].resp.osp_r2c0 <
                        game.clients[idx[j]].resp.osp_r2c0)
                        break;
                }
            }
        }

        for (k = count; k > j; k--) {
            idx[k] = idx[k - 1];
            score[k] = score[k - 1];
        }
        idx[j] = i;
        score[j] = curscore;
        count++;
    }

    for (i = 0; i < count; i++) {
        p = g_edicts + 1 + idx[i];
        p->client->resp.osp_r208 = i + 1;

        if (m_mode == 1) {
            // Qualifier mode: everyone chases the score of the last player still
            // inside the qualifying places.
            if ((int)qualifier_numspots->value >= 1 &&
                count > (int)qualifier_numspots->value) {
                if ((int)qualifier_numspots->value >= i + 1)
                    p->client->resp.osp_r0a8 =
                        score[(int)qualifier_numspots->value];
                else
                    p->client->resp.osp_r0a8 =
                        score[(int)qualifier_numspots->value - 1];
            } else
                p->client->resp.osp_r0a8 = 0;
        } else if (m_mode == 0) {
            // Plain DM: the leader chases second place, everybody else the
            // leader.
            if (!i) {
                if (count > 1)
                    p->client->resp.osp_r0a8 = score[1];
                else
                    p->client->resp.osp_r0a8 = 0;
            } else
                p->client->resp.osp_r0a8 = score[0];
        }
    }
}

// The two status-bar cells above the scoreboard: the score/fraglimit cell
// (CS_OSP_STATUS_DM) and the "+n ahead / -n behind" cell (CS_OSP_BEHIND).  A client
// in chasecam sees the target's numbers, not its own, which is what the
// separate `me` and `show` respawn pointers are for.  Both cells are only sent
// when something in them has actually changed.
// gamex86.dll: 100271AC..100274CA
// gamei386.so: 0004C798..0004CB48
void OSP_showFrags(edict_t *ent)
{
    char                scratch[32];
    char                line[32];
    client_respawn_t    *show;
    client_respawn_t    *mine;
    int                 i;

    mine = &ent->client->resp;

    if (mine->entered == ENTERED_ENTERED || mine->entered == 2 ||
        mine->entered == 16)
        show = mine;
    else if (!ent->client->chase_target) {
        OSP_removeChaseCam(ent);
        show = mine;
    } else
        show = &ent->client->chase_target->client->resp;

    if (mine->osp_r0a0 != show->score ||
        mine->osp_r098 != (int)fraglimit->value) {
        if (mine->entered == 2)
            Q_snprintf(scratch, sizeof(scratch), "%8s", "OBSERVE");
        else if (mine->entered == 16)
            Q_snprintf(scratch, sizeof(scratch), "%8s", "AUTOCAM");
        else if (!(int)fraglimit->value)
            Q_snprintf(scratch, sizeof(scratch), "%8i", show->score);
        else {
            Q_snprintf(line, sizeof(line), "%i/%i", show->score,
                       (int)fraglimit->value);
            Q_snprintf(scratch, sizeof(scratch), "%8s", line);
        }

        OSP_clientConfigString(ent, CS_OSP_STATUS_DM, scratch);
        mine->osp_r098 = (int)fraglimit->value;
    }

    if (mine->osp_r0a0 != show->score || mine->osp_r094 != show->osp_r0a8 ||
        mine->osp_r090 != active_clients) {
        if (mine->entered == 2 || mine->entered == 16) {
            Q_strlcpy(scratch, " ", sizeof(scratch));
            mine->osp_r090 = active_clients;
        } else {
            if (show->osp_r208 == 1 ||
                (m_mode == 1 &&
                 show->osp_r208 <= (int)qualifier_numspots->value)) {
                Q_snprintf(line, sizeof(line), "+ %i", show->score - show->osp_r0a8);
                Q_snprintf(scratch, sizeof(scratch), "%8s", line);
            } else {
                // Behind: the whole cell goes green.
                Q_snprintf(line, sizeof(line), "- %i", show->osp_r0a8 - show->score);
                Q_snprintf(scratch, sizeof(scratch), "%8s", line);
                for (i = 0; i < strlen(scratch); i++)
                    scratch[i] += 128;
            }
        }

        OSP_clientConfigString(ent, CS_OSP_BEHIND, scratch);
        mine->osp_r094 = show->osp_r0a8;
    }

    mine->osp_r0a0 = show->score;
}

// The match clock.  Pushes "MM:SS" into configstring CS_OSP_CLOCK and into the
// time_remaining serverinfo cvar once a second (time_update = framenum + 9);
// announces the 10 / 5 / 1 minute marks once each through the start_count
// bitmask, and blinks the last minute by writing the string in green -- every
// byte + 0x80 -- while blink_on_count is down to zero.  Before the match
// starts the same two cells count DOWN to sync_startframe instead.
// gamex86.dll: 100274CA..1002794B
// gamei386.so: 0004CB48..0004D05C
void OSP_updateClock(void)
{
    char    buf[32];
    int     mins;
    int     seconds;
    int     i;

    if (frag_offset && !start_suddendeath) {
        start_suddendeath = 1;
        gi.configstring(CS_OSP_CLOCK, "DEATH");
        gi.cvar_set("time_remaining", "SuddenDeath");
        return;
    }

    if (start_suddendeath)
        return;

    if (((sync_stat == 4 && connected_clients) || sync_stat == 8) &&
        level.framenum > time_update) {
        if (timelimit->value != 0) {
            mins = (int)(timelimit->value + overtime_timer -
                         (level.framenum - sync_frame) / 600) - 1;
            seconds = (int)((overtime_timer + timelimit->value) * 60 -
                            (level.framenum - sync_frame) / 10) - mins * 60 - 1;

            if (seconds == 60) {
                seconds = 0;
                mins++;
            }
            if (mins < 0) {
                seconds = 0;
                mins = 0;
            }

            if (!mins && seconds > 0)
                time_blink = 1;
            else {
                time_blink = 0;
                blink_on_count = 9;
            }

            if (mins < 10 && !(start_count & 1) && timelimit->value > 10) {
                start_count |= 1;
                gi.bprintf(PRINT_HIGH, "10 minutes remaining in match.\n");
            }
            if (mins < 5 && !(start_count & 2) && timelimit->value > 5) {
                start_count |= 3;
                gi.bprintf(PRINT_HIGH, "5 minutes remaining in match.\n");
            }
            if (mins < 1 && !(start_count & 4) && timelimit->value >= 1) {
                start_count |= 7;
                gi.bprintf(PRINT_HIGH, "1 minute remaining in match.\n");
            }
            if (!mins && seconds <= 10 && !(start_count & 8))
                start_count |= 0xf;

            Q_snprintf(buf, sizeof(buf), "%2i:%.2i", mins, seconds);
            gi.cvar_set("time_remaining", buf);
            time_update = level.framenum + 9;

            if (!blink_on_count)
                for (i = 0; i < strlen(buf); i++)
                    buf[i] += 128;

            gi.configstring(CS_OSP_CLOCK, buf);

            if (time_blink) {
                if (!blink_on_count--)
                    blink_off_count = 9;
                else if (!blink_off_count--)
                    blink_on_count = 9;
                else
                    blink_on_count = 0;
            }
            return;
        } else {
            Q_strlcpy(buf, "  OFF", sizeof(buf));
            gi.cvar_set("time_remaining", "NoTimelimit");
            gi.configstring(CS_OSP_CLOCK, buf);
            time_blink = 0;
            time_update = level.framenum + 60;
        }
    } else if (sync_stat > 0 && connected_clients &&
               level.framenum > time_update) {
        int mins;
        int seconds;

        mins = (sync_startframe - level.framenum) / 600;
        seconds = (sync_startframe - level.framenum) / 10 - mins * 60 + 1;

        if (seconds == 60) {
            seconds = 0;
            mins++;
        }
        if (mins < 0) {
            seconds = 0;
            mins = 0;
        }

        Q_snprintf(buf, sizeof(buf), "%2i:%.2i", mins, seconds);
        gi.cvar_set("time_remaining", buf);
        time_update = level.framenum + 9;
        gi.configstring(CS_OSP_CLOCK, buf);
    }
}

// Defined after OSP_showScores, its only intra-TU caller, so that the call
// stays out of line.
// gamex86.dll: 1002794B..1002798E
// gamei386.so: 0004D05C..0004D09F
void OSP_getDateInfo(char *out)
{
    time_t      t;
    struct tm   *tm;

    time(&t);
    tm = localtime(&t);
    if (tm)
        Q_snprintf(out, 32, "(%.19s)", asctime(tm));
    else
        Q_strlcpy(out, "()", 32);
}

// The match countdown beep.  resp.osp_r01c remembers the value of start_count
// this client was last told about, so each step is announced exactly once.
// Each of the four arms builds and unicasts its own stufftext.
// gamex86.dll: 1002798E..10027B1F
// gamei386.so: 0004D0A0..0004D15C
void OSP_checkAnnounce(edict_t *ent)
{
    char    buf[32];

    if (start_count && start_count != ent->client->resp.osp_r01c &&
        !level.intermission_framenum) {
        if (!(ent->client->resp.osp_r01c & 1)) {
            Q_strlcpy(buf, "play misc/secret.wav\n", sizeof(buf));
            gi.WriteByte(svc_stufftext);
            gi.WriteString(buf);
            gi.unicast(ent, false);
        } else if (!(ent->client->resp.osp_r01c & 2)) {
            Q_strlcpy(buf, "play misc/secret.wav\n", sizeof(buf));
            gi.WriteByte(svc_stufftext);
            gi.WriteString(buf);
            gi.unicast(ent, false);
        } else if (!(ent->client->resp.osp_r01c & 4)) {
            Q_strlcpy(buf, "play misc/secret.wav\n", sizeof(buf));
            gi.WriteByte(svc_stufftext);
            gi.WriteString(buf);
            gi.unicast(ent, false);
        } else if (ent->client->resp.osp_r01c < start_count) {
            Q_strlcpy(buf, "play world/10_0.wav", sizeof(buf));
            gi.WriteByte(svc_stufftext);
            gi.WriteString(buf);
            gi.unicast(ent, false);
        }

        ent->client->resp.osp_r01c = start_count;
    }
}

// The player-ID overlay's line-of-sight test.  Same shape as loc_CanSee, but
// it bails on a MOVETYPE_PUSH target and traces from the *other* entity's
// eyes.
// gamex86.dll: 10027B1F..10027BE4
// gamei386.so: 0004D15C..0004D200
bool PlayerIdCanSee(edict_t *targ, edict_t *other)
{
    trace_t     trace;
    vec3_t      targpoint;
    vec3_t      viewpos;

    if (targ->movetype == MOVETYPE_PUSH)
        return false;

    VectorCopy(other->s.origin, targpoint);
    targpoint[2] += other->viewheight;
    VectorCopy(targ->s.origin, viewpos);
    viewpos[2] += targ->viewheight;

    trace = gi.trace(targpoint, vec3_origin, vec3_origin, viewpos, other,
                     MASK_SOLID);
    if (trace.fraction == 1.0f)
        return true;
    return false;
}

// The player-ID overlay.  Pick whichever in-play client is closest to the
// crosshair -- largest forward.dir, and at least 0.9, so roughly a 25 degree
// cone -- confirm line of sight, and push the name to configstring CS_OSP_ID.
// resp.osp_r038 caches the last string sent so the unicast only goes out when
// it changes.  Returns the configstring index, or 0 when there is nobody to
// name, which is what OSP_setStats puts in ps.stats[16].
// gamex86.dll: 10027BE4..10027EBE
// gamei386.so: 0004D200..0004D5F5
int OSP_setID(edict_t *ent)
{
    char        line[64];
    vec3_t      forward;
    vec3_t      dir;
    int         i;
    float       bestdp = 0;
    edict_t     *best_ent;
    edict_t     *cl;
    float       d;

    AngleVectors(ent->client->v_angle, forward, NULL, NULL);
    best_ent = NULL;

    for (i = 1; i <= game.maxclients; i++) {
        cl = g_edicts + i;

        if (!cl->inuse || cl->client->resp.osp_r240 != 2 ||
            cl == ent->client->chase_target)
            continue;

        if ((cl->waterlevel >= 3 && ent->waterlevel < 3) ||
            (cl->waterlevel < 3 && ent->waterlevel >= 3))
            continue;

        VectorSubtract(cl->s.origin, ent->s.origin, dir);
        VectorNormalize(dir);
        d = DotProduct(forward, dir);

        if (d > bestdp && d > 0.9f && PlayerIdCanSee(ent, cl)) {
            bestdp = d;
            best_ent = cl;
        }
    }

    if (bestdp > 0.9f) {
        if (m_mode == 2 && (ent->client->resp.team == 2 ||
                            best_ent->client->resp.team == ent->client->resp.team)) {
            Q_snprintf(line, sizeof(line), "Teammate \"%s\"\n",
                       best_ent->client->pers.greenname);

            if (strcmp(ent->client->resp.osp_r038, line)) {
                Q_strlcpy(ent->client->resp.osp_r038, line,
                          sizeof(ent->client->resp.osp_r038));
                OSP_clientConfigString(ent, CS_OSP_ID, line);
            }

            return CS_OSP_ID;
        } else {
            if (ent->client->resp.osp_r204) {
                Q_snprintf(line, sizeof(line), "Viewing \"%s\"",
                           best_ent->client->pers.netname);
                for (i = 0; i < strlen(line); i++)
                    line[i] += 128;

                if (strcmp(ent->client->resp.osp_r038, line)) {
                    Q_strlcpy(ent->client->resp.osp_r038, line,
                              sizeof(ent->client->resp.osp_r038));
                    OSP_clientConfigString(ent, CS_OSP_ID, line);
                }

                return CS_OSP_ID;
            }
        }
    }

    return 0;
}

// allow_id 2 and 3 are the server-locked off/on settings and simply force the
// client's flag; anything else toggles it.
// gamex86.dll: 10027EBE..10027F9B
// gamei386.so: 0004D5F8..0004D6FE
bool OSP_changeID(edict_t *ent)
{
    if ((int)allow_id->value == 2) {
        gi.cprintf(ent, PRINT_HIGH, "ID tagging (OFF) cannot be changed.\n");
        ent->client->resp.osp_r204 = 0;
        return false;
    }

    if ((int)allow_id->value == 3) {
        gi.cprintf(ent, PRINT_HIGH, "ID tagging (ON) cannot be changed.\n");
        ent->client->resp.osp_r204 = 1;
        return true;
    }

    if ((ent->client->resp.osp_r204 =
             1 - ent->client->resp.osp_r204)) {
        gi.cprintf(ent, PRINT_HIGH, "Player ID tagging enabled.\n");
        return true;
    }

    gi.cprintf(ent, PRINT_HIGH, "Player ID tagging disabled.\n");
    return false;
}

// allow_id 0/1 pass straight through, 2 and 3 map onto 0 and 1, anything
// higher clamps to 1.
// gamex86.dll: 10027F9B..10027FFE
// gamei386.so: 0004D700..0004D7A6
int OSP_initID(void)
{
    if ((int)allow_id->value <= 3 && (int)allow_id->value >= 0) {
        if ((int)allow_id->value > 1)
            return (int)allow_id->value - 2;
        return (int)allow_id->value;
    }
    return 1;
}

// gamex86.dll: 10027FFE..100280F6
// gamei386.so: 0004D7A8..0004D890
bool loc_CanSee(edict_t *targ, edict_t *other)
{
    trace_t     trace;
    vec3_t      targpoints[8];
    vec3_t      viewpoint;
    int         i;

    if (targ->movetype == MOVETYPE_PUSH)
        return false;

    loc_buildboxpoints(targpoints, targ->s.origin, targ->mins, targ->maxs);

    VectorCopy(other->s.origin, viewpoint);
    viewpoint[2] += other->viewheight;

    for (i = 0; i < 8; i++) {
        trace = gi.trace(viewpoint, vec3_origin, vec3_origin, targpoints[i],
                         other, MASK_SOLID);
        if (trace.fraction == 1.0f)
            return true;
    }
    return false;
}

// id's own build_box_points, bug included: p[6] and p[7] are built from p[0]
// rather than from p[4], so two of the eight "corners" are not corners of the
// maxs box at all.
// gamex86.dll: 100280F6..100282C1
// gamei386.so: 0004D890..0004D984
void loc_buildboxpoints(vec3_t p[8], vec3_t org, vec3_t mins, vec3_t maxs)
{
    VectorAdd(org, mins, p[0]);
    VectorCopy(p[0], p[1]);
    p[1][0] -= mins[0];
    VectorCopy(p[0], p[2]);
    p[2][1] -= mins[1];
    VectorCopy(p[0], p[3]);
    p[3][0] -= mins[0];
    p[3][1] -= mins[1];
    VectorAdd(org, maxs, p[4]);
    VectorCopy(p[4], p[5]);
    p[5][0] -= maxs[0];
    // id had p[0] here, which put these two outside of the box
    VectorCopy(p[4], p[6]);
    p[6][1] -= maxs[1];
    VectorCopy(p[4], p[7]);
    p[7][0] -= maxs[0];
    p[7][1] -= maxs[1];
}

// True when this entity is one the allow_* cvars have switched off, so
// DoRespawn and droptofloor can leave it out of the world.  Ammo goes when
// every weapon that eats it has gone, which is why ammo_shells and
// ammo_bullets test two cvars each.  Two quirks are the target's own and are
// reproduced: ammo_grenades is tested twice, and allow_supershotgun is the one
// cvar read through an int cast rather than compared against 0.0.

// gamex86.dll: 100282C1..100288FE
// gamei386.so: 0004D984..0004DF7A
bool OSP_disableItems(edict_t *ent)
{
    cvar_t  *a_sg;
    cvar_t  *a_ssg;
    cvar_t  *a_mg;
    cvar_t  *a_cg;
    cvar_t  *a_gl;
    cvar_t  *a_rl;
    cvar_t  *a_hb;
    cvar_t  *a_rg;
    cvar_t  *a_bfg;
    cvar_t  *a_g;
    cvar_t  *a_c;
    cvar_t  *a_pscreen;
    cvar_t  *a_pshield;
    cvar_t  *a_Quad;
    cvar_t  *a_invul;
    cvar_t  *a_AP;

    a_sg = gi.cvar("allow_shotgun", "1", 0);
    a_ssg = gi.cvar("allow_supershotgun", "1", 0);
    a_mg = gi.cvar("allow_machinegun", "1", 0);
    a_cg = gi.cvar("allow_chaingun", "1", 0);
    a_gl = gi.cvar("allow_grenadelauncher", "1", 0);
    a_rl = gi.cvar("allow_rocketlauncher", "1", 0);
    a_hb = gi.cvar("allow_hyperblaster", "1", 0);
    a_rg = gi.cvar("allow_railgun", "1", 0);
    a_bfg = gi.cvar("allow_bfg", "1", 0);
    a_g = gi.cvar("allow_ammo_grenades", "1", 0);
    a_c = gi.cvar("allow_ammo_cells", "1", 0);
    a_pscreen = gi.cvar("allow_item_powerscreen", "1", 0);
    a_pshield = gi.cvar("allow_item_powershield", "1", 0);
    a_Quad = gi.cvar("allow_item_quad", "1", 0);
    a_invul = gi.cvar("allow_item_invul", "1", 0);
    a_AP = gi.cvar("allow_item_pack", "1", 0);

    if (!strcmp(ent->classname, "weapon_shotgun") && a_sg->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_supershotgun") &&
        !(int)a_ssg->value)
        return true;
    if (!strcmp(ent->classname, "weapon_machinegun") && a_mg->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_chaingun") && a_cg->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_grenadelauncher") &&
        a_gl->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_rocketlauncher") &&
        a_rl->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_hyperblaster") &&
        a_hb->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_railgun") && a_rg->value == 0)
        return true;
    if (!strcmp(ent->classname, "weapon_bfg") && a_bfg->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_grenades") && a_g->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_shells") && a_sg->value == 0 &&
        a_ssg->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_bullets") && a_mg->value == 0 &&
        a_cg->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_rockets") && a_rl->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_slugs") && a_rg->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_grenades") && a_g->value == 0)
        return true;
    if (!strcmp(ent->classname, "ammo_cells") && a_c->value == 0)
        return true;
    if (!strcmp(ent->classname, "item_power_screen") &&
        a_pscreen->value == 0)
        return true;
    if (!strcmp(ent->classname, "item_power_shield") &&
        a_pshield->value == 0)
        return true;
    if (!strcmp(ent->classname, "item_quad") && a_Quad->value == 0)
        return true;
    if (!strcmp(ent->classname, "item_invulnerability") && a_invul->value == 0)
        return true;
    if (!strcmp(ent->classname, "item_pack") && a_AP->value == 0)
        return true;

    return false;
}

// gamex86.dll: 100288FE..10028A9E
// gamei386.so: 0004DF7C..0004E187
int OSP_checkItems(void)
{
    cvar_t      *a_bfg;
    cvar_t      *a_pscreen;
    cvar_t      *a_pshield;
    cvar_t      *a_Quad;
    cvar_t      *a_invul;
    int         items;

    items = 0;
    a_bfg = gi.cvar("allow_bfg", "1", 0);
    a_pscreen = gi.cvar("allow_item_powerscreen", "1", 0);
    a_pshield = gi.cvar("allow_item_powershield", "1", 0);
    a_Quad = gi.cvar("allow_item_quad", "1", 0);
    a_invul = gi.cvar("allow_item_invul", "1", 0);

    if ((int)a_bfg->value)
        items |= 8;
    if ((int)a_pscreen->value)
        items |= 0x10;
    if ((int)a_pshield->value)
        items |= 0x10;
    if ((int)a_Quad->value)
        items |= 1;
    if ((int)a_invul->value)
        items |= 2;

    if (m_mode < 2) {
        if ((int)ffa_hurtself->value)
            items |= 0x40;
    }

    if (m_mode > 1) {
        if ((int)team_hurtteam->value)
            items |= 0x80;
        if ((int)team_hurtself->value)
            items |= 0x40;
    }

    if ((int)dmflags->value & DF_QUAD_DROP)
        items |= 4;
    if ((int)dmflags->value & DF_WEAPONS_STAY)
        items |= 0x20;

    return items;
}

// Make the world agree with item_settings after a vote has changed it: spawn
// or remove each affected pickup, then move the matching allow_* cvar so
// OSP_disableItems keeps it that way.  Cells are only ever spawned, never
// removed -- both the BFG and power armour eat them, so neither arm can know
// the other consumer is gone.  The last two bits are dmflags rather than
// cvars: 4 is DF_QUAD_DROP, 0x20 is DF_WEAPONS_STAY.
// gamex86.dll: 10028A9E..10028EFC
// gamei386.so: 0004E188..0004E74A
void OSP_changeItems(void)
{
    char    buf[32];
    cvar_t  *a_bfg;
    cvar_t  *a_c;
    cvar_t  *a_pscreen;
    cvar_t  *a_pshield;
    cvar_t  *a_Quad;
    cvar_t  *a_invul;
    int     dmf;

    a_bfg = gi.cvar("allow_bfg", "1", 0);
    a_c = gi.cvar("allow_ammo_cells", "1", 0);
    a_pscreen = gi.cvar("allow_item_powerscreen", "1", 0);
    a_pshield = gi.cvar("allow_item_powershield", "1", 0);
    a_Quad = gi.cvar("allow_item_quad", "1", 0);
    a_invul = gi.cvar("allow_item_invul", "1", 0);

    if (item_settings & 1) {
        if (!(int)a_Quad->value)
            OSP_spawnItem("item_quad");
        gi.cvar_set("allow_item_quad", "1");
    } else {
        if ((int)a_Quad->value)
            OSP_removeItem("item_quad");
        gi.cvar_set("allow_item_quad", "0");
    }

    if (item_settings & 2) {
        if (!(int)a_invul->value)
            OSP_spawnItem("item_invulnerability");
        gi.cvar_set("allow_item_invul", "1");
    } else {
        if ((int)a_invul->value)
            OSP_removeItem("item_invulnerability");
        gi.cvar_set("allow_item_invul", "0");
    }

    if (item_settings & 8) {
        if (!(int)a_bfg->value)
            OSP_spawnItem("weapon_bfg");
        if (!(int)a_c->value)
            OSP_spawnItem("ammo_cells");
        gi.cvar_set("allow_bfg", "1");
        gi.cvar_set("allow_ammo_cells", "1");   // or there are none on the next level
    } else {
        if ((int)a_bfg->value)
            OSP_removeItem("weapon_bfg");
        gi.cvar_set("allow_bfg", "0");
    }

    if (item_settings & 0x10) {
        if (!(int)a_pscreen->value)
            OSP_spawnItem("item_power_screen");
        if (!(int)a_pshield->value)
            OSP_spawnItem("item_power_shield");
        if (!(int)a_c->value)
            OSP_spawnItem("ammo_cells");
        gi.cvar_set("allow_item_powershield", "1");
        gi.cvar_set("allow_item_powerscreen", "1");
        gi.cvar_set("allow_ammo_cells", "1");
    } else {
        if ((int)a_pscreen->value)
            OSP_removeItem("item_power_screen");
        if ((int)a_pshield->value)
            OSP_removeItem("item_power_shield");
        gi.cvar_set("allow_item_powershield", "0");
        gi.cvar_set("allow_item_powerscreen", "0");
    }

    if (m_mode > 1) {
        if (item_settings & 0x40) {
            gi.cvar_set("team_hurtself", "1");
            teams[0].osp_m120 = 1;
            teams[1].osp_m120 = 1;
        } else {
            gi.cvar_set("team_hurtself", "0");
            teams[0].osp_m120 = 0;
            teams[1].osp_m120 = 0;
        }
    } else {
        if (item_settings & 0x40)
            gi.cvar_set("ffa_hurtself", "1");
        else
            gi.cvar_set("ffa_hurtself", "0");
    }

    if (m_mode > 1) {
        if (item_settings & 0x80) {
            gi.cvar_set("team_hurtteam", "1");
            teams[0].osp_m11c = 1;
            teams[1].osp_m11c = 1;
        } else {
            gi.cvar_set("team_hurtteam", "0");
            teams[0].osp_m11c = 0;
            teams[1].osp_m11c = 0;
        }
    }

    dmf = (int)dmflags->value;

    if (item_settings & 4)
        dmf |= DF_QUAD_DROP;
    else
        dmf &= ~DF_QUAD_DROP;

    if (item_settings & 0x20)
        dmf |= DF_WEAPONS_STAY;
    else
        dmf &= ~DF_WEAPONS_STAY;

    Q_snprintf(buf, sizeof(buf), "%d", dmf);
    gi.cvar_set("dmflags", buf);
}

// gamex86.dll: 10028EFC..10028F98
// gamei386.so: 0004E74C..0004E823
void OSP_removeItem(char *classname)
{
    edict_t     *ent;
    int         t;

    for (ent = &g_edicts[(int)game.maxclients + 1],
         t = game.maxclients + 1;
         t < globals.num_edicts;
         t++, ent++) {
        if (!ent->inuse)
            continue;
        if (strcmp(classname, ent->classname))
            continue;
        // one that somebody has dropped never comes back
        if (ent->spawnflags & (DROPPED_ITEM | DROPPED_PLAYER_ITEM))
            G_FreeEdict(ent);
        else if (!ent->team)
            SetRespawn(ent, 65000);
        // Another of its team can take its place.  With v2.75 nothing came there any more.
        else if (!(ent->svflags & SVF_NOCLIENT))
            SetRespawn(ent, 1);
    }
}

// gamex86.dll: 10028F98..10029052
// gamei386.so: 0004E824..0004E911
void OSP_spawnItem(char *classname)
{
    edict_t     *ent;
    int         t;

    for (ent = &g_edicts[(int)game.maxclients + 1],
         t = game.maxclients + 1;
         t < globals.num_edicts;
         t++, ent++) {
        if (!ent->inuse)
            continue;

        if (!strcmp(classname, ent->classname) &&
            (!ent->team || ent == ent->teammaster))
            ent->nextthink = level.framenum - 1.0f;
    }
}

// The pre-match state machine, one step per frame.  sync_stat 0 is warmup and
// only nags the unready every 90 seconds; 1 is the countdown, and when it
// expires voting shuts off, the teams lock, every client is re-seeded and the
// map is swept clean of gibs and bodies; 2 is the last ten seconds, and when
// THAT expires everybody is killed into a fresh spawn, the sweep runs again
// and the match goes live at sync_stat 4.
// The `sync_stat = 4; ...; sync_stat = 2;` pairs are the target's own: they
// exist so the functions called in between (OSP_DoRankSort, Cmd_Kill_f) see a
// running match rather than a countdown.
// gamex86.dll: 10029052..10029A1C
// gamei386.so: 0004E914..0004F393
void OSP_checkSync(void)
{
    if (sync_stat > 2 || level.intermission_framenum != 0)
        return;

    if (!sync_stat && level.framenum > sync_frame) {
        int         notrdy;
        int         i;
        edict_t     *ent;

        notrdy = 0;

        if (active_clients > 1 && !(int)match_strictmode->value) {
            for (i = 1; i <= game.maxclients; i++) {
                ent = g_edicts + i;

                if (!ent->inuse || !ent->client ||
                    ent->client->resp.entered != ENTERED_ENTERED)
                    continue;

                if (!ent->client->resp.osp_r20c) {
                    notrdy++;

                    if (!(ent->flags & FL_OSP_NOCMD))
                        gi.cprintf(ent, PRINT_HIGH,
                                   "Type \"ready\" at console to start.\n");
                }
            }

            gi.bprintf(PRINT_CHAT, "%d players not ready.\n", notrdy);
        }

        sync_frame = level.framenum + 900;
    }

    if (sync_stat == 1 && level.framenum > sync_frame) {
        char        userinfo[512];
        int         i;
        edict_t     *ent;

        // A vote that still runs is over, like one whose time is up.  v2.75 only
        // switched it off, and what was left of it got into the next one: the "no"
        // votes counted there, and whoever had voted could not vote again.
        // It also told everybody "Voting now disabled.", which was not so: whoever plays
        // can vote in a match as well.
        if (vote_inprogress) {
            gi.bprintf(PRINT_HIGH, "Match begins. Vote failed. No changes made.\n");
            OSP_Stats_Vote("Fail", NULL, NULL);
            OSP_clearVotes();
            OSP_closeMenus();
        }

        if (m_mode == 2) {
            if ((int)match_latejoin->value <= 2) {
                teams[0].osp_m0f4 = 1;
                teams[1].osp_m0f4 = 1;
                gi.bprintf(PRINT_HIGH, "Teams locked.\n");
            } else {
                teams[0].osp_m0f4 = 0;
                teams[1].osp_m0f4 = 0;
            }
        }

        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;

            if (!ent->inuse || !ent->client || (ent->flags & FL_OSP_NOCMD))
                continue;

            gi.WriteByte(svc_stufftext);
            gi.WriteString("play world/10_0.wav\n");
            gi.unicast(ent, true);

            if (ent->client->resp.entered != ENTERED_ENTERED)
                continue;

            Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
            InitClientPersistant(ent->client, false);
            ent->client->pers.health = 150;
            ent->client->latched_buttons = 0;
            ent->client->newweapon = NULL;
            ent->client->pers.weapon = NULL;
            ChangeWeapon(ent);
            ent->client->pers.lastweapon = NULL;
        }

        for (i = 1; i < globals.num_edicts; i++) {
            ent = g_edicts + i;

            if (!ent->inuse)
                continue;

            if ((ent->s.effects & EF_GIB) &&
                strcmp(ent->classname, "bodyque")) {
                G_FreeEdict(ent);
                continue;
            }
            if (!strcmp(ent->classname, "bodyque")) {
                gi.unlinkentity(ent);
                ent->s.origin[0] = 0;
                ent->s.origin[1] = 0;
                ent->s.origin[2] = 0;
                ent->s.modelindex = 0;
                ent->solid = SOLID_NOT;
                ent->svflags |= SVF_NOCLIENT;
                gi.linkentity(ent);
            }
        }

        if (rune_stat)
            OSP_removeRunes();

        sync_stat = 2;
        sync_frame = level.framenum + 100;
    }

    if (sync_stat == 2 && level.framenum > sync_frame) {
        char        sndcmd[80];
        char        clinfo[512];
        int         i;
        int         j;
        edict_t     *ent;

        sync_stat = 4;
        OSP_DoRankSort();
        sync_stat = 2;

        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;

            if (!ent->inuse || !ent->client)
                continue;

            if (ent->client->resp.entered != ENTERED_ENTERED) {
                Q_strlcpy(sndcmd, "play misc/bigtele.wav\n", sizeof(sndcmd));
                gi.WriteByte(svc_stufftext);
                gi.WriteString(sndcmd);
                gi.unicast(ent, true);
                continue;
            }

            Cmd_Kill_f(ent);
            sync_stat = 4;
            sync_stat = 2;

            ent->client->latched_buttons = 0;
            ent->client->resp.osp_r0a0 = -1998;
            ent->client->resp.osp_r09c = -1;

            if (m_mode < 2)
                ent->client->ps.stats[20] = CS_OSP_RANK;
            else {
                for (j = 0; j < 2; j++) {
                    teams[j].osp_m110 = -1999;
                    teams[j].osp_m0f8 = 0;

                    if ((int)match_latejoin->value <= 2 || m_mode == 3)
                        teams[j].osp_m0f4 = 1;

                    teams[j].osp_m0fc = 0;
                    teams[j].osp_m100 = 0;
                    teams[j].osp_m104 = 0;
                    teams[j].osp_m108 = 0;
                    teams[j].osp_m10c = (int)match_timeouts->value;
                    ent->client->resp.osp_r2d0 = (int)match_timeouts->value;
                }
            }

            if (!(ent->flags & FL_OSP_NOCMD)) {
                sndcmd[0] = 0;

                if (m_mode == 1) {
                    if ((int)qualifier_forceskins->value) {
                        if ((int)match_startsound->value)
                            Q_snprintf(sndcmd, sizeof(sndcmd),
                                       "play misc/bigtele.wav; skin %s\n",
                                       qualifier_skinname->string);
                        else
                            Q_snprintf(sndcmd, sizeof(sndcmd), "skin %s\n",
                                       qualifier_skinname->string);
                    } else if ((int)match_startsound->value)
                        Q_strlcpy(sndcmd, "play misc/bigtele.wav\n", sizeof(sndcmd));
                } else if ((int)match_startsound->value)
                    Q_strlcpy(sndcmd, "play misc/bigtele.wav\n", sizeof(sndcmd));

                if (sndcmd[0]) {
                    gi.WriteByte(svc_stufftext);
                    gi.WriteString(sndcmd);
                    gi.unicast(ent, true);
                }
            } else if (m_mode == 1 && (int)qualifier_forceskins->value) {
                Q_strlcpy(clinfo, ent->client->pers.userinfo, sizeof(clinfo));
                Info_SetValueForKey(clinfo, "skin", qualifier_skinname->string);
                ClientUserinfoChanged(ent, clinfo);
            }

            if (m_mode == 2)
                OSP_initTeamFrags(ent);
        }

        for (i = 1; i < globals.num_edicts; i++) {
            ent = g_edicts + i;

            if (!ent->inuse)
                continue;

            if ((ent->s.effects & EF_GIB) && strcmp(ent->classname, "bodyque")) {
                G_FreeEdict(ent);
                continue;
            }
            if (!strcmp(ent->classname, "bodyque")) {
                gi.unlinkentity(ent);
                ent->s.origin[0] = 0;
                ent->s.origin[1] = 0;
                ent->s.origin[2] = 0;
                ent->s.modelindex = 0;
                ent->solid = SOLID_NOT;
                ent->svflags |= SVF_NOCLIENT;
                gi.linkentity(ent);
            }
        }

        OSP_setAllAccuracy();
        OSP_clearClients();

        sync_frame = level.framenum;
        sync_time = level.time;

        gi.bprintf(PRINT_HIGH, "Match has started!\n");
        sync_stat = 4;
        OSP_Stats_MatchStart();

        if (rune_stat) {
            runespawn = 0;
            OSP_setupRuneSpawn(5);
        }
    }
}

// gamex86.dll: 10029A1C..10029EC2
// gamei386.so: 0004F394..0004F9F6
int OSP_CheckReady(void)
{
    char    userinfo[512];
    int     i;
    int     readycnt = 0;
    int     syncret = 0;
    edict_t *ent;

    if (sync_stat > 0)
        return syncret;

    if (m_mode > 1 && (!OSP_teamCount(0) || !OSP_teamCount(1))) {
        gi.bprintf(PRINT_HIGH, "Not enough players to start match.\n");
        sync_stat = 0;
        return syncret;
    }

    if (active_clients < 2) {
        gi.bprintf(PRINT_HIGH, "Not enough players to start match.\n");
        sync_stat = 0;
        return syncret;
    }

    readycnt = OSP_countReady();

    if (readycnt <= active_clients *
        (100 - (int)match_prestartpercent->value) / 100 &&
        readycnt > active_clients *
        (100 - (int)match_readypercent->value) / 100) {
        syncret = 1;

        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;

            if (!ent->inuse || !ent->client)
                continue;

            if (!(ent->flags & FL_OSP_NOCMD)) {
                if (!ent->client->resp.osp_r20c)
                    gi.cprintf(ent, PRINT_CHAT,
                               "Warmup mode over. Ready up!\n");
                else
                    gi.cprintf(ent, PRINT_HIGH,
                               "Warmup mode over. Waiting for others to ready up.\n");
            }

            Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
            InitClientPersistant(ent->client, false);
            ent->client->pers.health = 150;
            ent->client->latched_buttons = 0;
            ent->client->newweapon = NULL;
            ent->client->pers.weapon = NULL;
            ChangeWeapon(ent);
            ent->client->pers.lastweapon = NULL;
        }
    }

    if (readycnt <= active_clients *
        (100 - (int)match_readypercent->value) / 100) {
        syncret = 2;

        if (m_mode < 2)
            gi.configstring(CS_OSP_STATUS_DM, "STARTING");
        else {
            gi.configstring(CS_OSP_SCORE(0), "     STARTING");
            gi.configstring(CS_OSP_SCORE(1), "     STARTING");
        }

        OSP_setShowParams();

        for (i = 1; i <= game.maxclients; i++) {
            ent = g_edicts + i;

            if (!ent->inuse || !ent->client)
                continue;

            ent->client->ps.stats[17] = CS_OSP_CLOCK;
            ent->client->resp.osp_r0ac = level.framenum;

            Q_strlcpy(userinfo, ent->client->pers.userinfo, sizeof(userinfo));
            InitClientPersistant(ent->client, false);
            ent->client->pers.health = 150;
            ent->client->latched_buttons = 0;
            ent->client->newweapon = NULL;
            ent->client->pers.weapon = NULL;
            ChangeWeapon(ent);
            ent->client->pers.lastweapon = NULL;
            ent->client->resp.osp_r010 = 0;

            if ((int)match_countinfo->value)
                OSP_showinfo_cmd(ent);
        }

        gi.bprintf(PRINT_HIGH, "All players ready... countdown starts!\n");
        sync_stat = 1;

        if ((int)match_countdown->value < 14)
            gi.cvar_set("match_countdown", "14");

        sync_frame = level.framenum +
                     ((int)match_countdown->value - 10) * 10;
        sync_startframe = level.framenum + (int)match_countdown->value * 10;
        time_update = 0;

        if ((int)demo_referee->value || (int)demo_player->value)
            OSP_startDemos();
    }

    return syncret;
}

// gamex86.dll: 10029EC2..10029F43
// gamei386.so: 0004F9F8..0004FA6C
int OSP_countReady(void)
{
    edict_t     *ent;
    int         i;
    int         count;

    count = 0;
    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client ||
            ent->client->resp.entered != ENTERED_ENTERED)
            continue;

        if (!ent->client->resp.osp_r20c)
            count++;
    }
    return count;
}

// A pause is over at once, without the five seconds until the match goes on.
void OSP_endPause(void)
{
    edict_t     *ent;
    int         i;

    if (!match_paused)
        return;

    match_paused = 0;
    who_paused = -1;
    end_timeout = -1;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client || ent->client->resp.entered > 2)
            continue;       // cameras never predict

        ent->client->ps.pmove.pm_flags &= ~PMF_NO_PREDICTION;
    }
}

// Recount the clients every frame and decide whether the match can still go
// on.  A qualifier that drops below two players, or a team/1v1 side that
// empties out, ends the match here: the logs are closed and restarted, every
// client's demo is stopped and its connect/mode lines are re-emitted so the
// fresh log has a full player list.  When nobody is left the pause is lifted
// too, which is what clears PMF_NO_PREDICTION off the frozen clients.
// gamex86.dll: 10029F43..1002A625
// gamei386.so: 0004FA6C..00050114
void OSP_checkHalt(int team)
{
    char    scratch[64];
    int     bots;
    int     t;
    edict_t *targ;

    connected_clients = 0;
    active_clients = 0;
    bots = 0;

    for (t = 1; t <= game.maxclients; t++) {
        targ = g_edicts + t;

        if (targ->inuse && targ->client && targ->client->pers.connected) {
            connected_clients++;

            if (targ->client->resp.entered == ENTERED_ENTERED)
                active_clients++;
            if (targ->flags & FL_OSP_BOT)
                bots++;
        }
    }

    botglobals.numbots = bots;
    OSP_countVotedBots();

    if (level.intermission_framenum == 0) {
        if (sync_stat == 4) {
            if (m_mode == 1 && active_clients <= 1) {
                gi.bprintf(PRINT_HIGH,
                           "Not enough players for match!  Match terminated.\n");
                OSP_allnotready_svcmd(false);
                OSP_clearClients();
                OSP_Stats_AccuracyAll();
                OSP_Stats_MatchEnd("qualifier not enough players");
                OSP_Stats_GameInit();

                for (t = 1; t <= game.maxclients; t++) {
                    targ = g_edicts + t;

                    if (!targ->inuse || !targ->client)
                        continue;

                    if (targ->client->resp.osp_r234) {
                        gi.WriteByte(svc_stufftext);
                        gi.WriteString("stop\n");
                        gi.unicast(targ, true);
                    }

                    OSP_Stats_PlayerConnect(targ);
                    OSP_setSingleAccuracy(targ);
                    targ->client->resp.osp_r248 = 0;

                    if (targ->client->resp.entered == 1) {
                        OSP_Stats_PlayerRespawn(targ);
                        OSP_Stats_PlayerEnter(targ);
                    } else if (targ->client->resp.entered == 2)
                        OSP_Stats_PlayerMode(targ, "Observe");
                    else if (targ->client->resp.entered == 16)
                        OSP_Stats_PlayerMode(targ, "Autocam");
                    else
                        OSP_Stats_PlayerMode(targ, "Chasecam");
                }
            } else if (team != 2 && !OSP_teamCount(team)) {
                for (t = 0; t < 2; t++) {
                    teams[t].osp_m0f8 = 0;
                    teams[t].osp_m0f4 = 0;
                    teams[t].osp_m100 = 0;
                    teams[t].osp_m0fc = 0;
                    teams[t].osp_m104 = 0;
                    teams[t].osp_m108 = 0;
                    teams[t].osp_m124 = 0;
                }

                if (m_mode == 2) {
                    if (sync_stat > 2)
                        gi.bprintf(PRINT_HIGH,
                                   "%s forfeits! %s wins by default!\n",
                                   teams[team].netname, teams[1 - team].netname);
                    else
                        gi.bprintf(PRINT_HIGH,
                                   "No team to play! Match terminated.\n");

                    Q_snprintf(scratch, sizeof(scratch),
                               "teamplay not enough players (%s)",
                            teams[team].netname);
                } else {
                    if (sync_stat > 2)
                        gi.bprintf(PRINT_HIGH,
                                   "%s forfeits! %s wins by default!\n",
                                   teams[team].netname, teams[1 - team].netname);
                    else
                        gi.bprintf(PRINT_HIGH,
                                   "No opponent to play! Match terminated.\n");

                    Q_snprintf(scratch, sizeof(scratch), "1v1 (%s) left",
                               teams[team].netname);
                }

                OSP_Stats_AccuracyAll();
                OSP_Stats_MatchEnd(scratch);
                OSP_allnotready_svcmd(false);
                OSP_clearClients();
                OSP_Stats_GameInit();

                for (t = 1; t <= game.maxclients; t++) {
                    targ = g_edicts + t;

                    if (!targ->inuse || !targ->client)
                        continue;

                    if (targ->client->resp.osp_r234) {
                        gi.WriteByte(svc_stufftext);
                        gi.WriteString("stop\n");
                        gi.unicast(targ, true);
                    }

                    OSP_Stats_PlayerConnect(targ);
                    OSP_setSingleAccuracy(targ);
                    targ->client->resp.osp_r248 = 0;

                    if (targ->client->resp.entered == 1) {
                        OSP_Stats_PlayerRespawn(targ);
                        OSP_Stats_TeamJoin(targ);
                        OSP_Stats_PlayerEnter(targ);
                    } else if (targ->client->resp.entered == 2)
                        OSP_Stats_PlayerMode(targ, "Observe");
                    else if (targ->client->resp.entered == 16)
                        OSP_Stats_PlayerMode(targ, "Autocam");
                    else
                        OSP_Stats_PlayerMode(targ, "Chasecam");
                }
            }
        } else if (sync_stat < 4 && active_clients > 1)
            OSP_CheckReady();

        if (!active_clients ||
            (!(int) team_duelrecover->value && active_clients == 1)) {
            if (m_mode > 1 && !active_clients)
                OSP_teamReset();

            OSP_endPause();
        }
    }
}

// Somebody's line in the accuracy table, for whoever fires a shot or is hit by one.
//
// Not everybody has one.  A shot can be in the air when its owner drops out, and hit when
// they, or somebody else, are loading in the same place: resp.clientid is -1 until they are
// in the game.  v2.75 counted the hit all the same, in front of the table.  And a
// target_blaster is no player at all, so the first shot of one ended the server.  What such
// a shot does is written where nobody reads it.
p_acc_t *OSP_accuracyOf(const edict_t *ent)
{
    static p_acc_t  nobody;

    if (!ent || !ent->client || ent->client->resp.clientid < 0 ||
        ent->client->resp.clientid >= q_countof(p_acc))
        return &nobody;
    return &p_acc[ent->client->resp.clientid];
}

// gamex86.dll: 1002A625..1002A762
// gamei386.so: 00050114..00050238
void OSP_setAllAccuracy(void)
{
    edict_t     *ent;
    int         i;
    int         j;
    int         cid;

    for (i = 0; i < game.maxclients; i++) {
        ent = g_edicts + i + 1;
        if (!ent->inuse || !ent->client ||
            ent->client->resp.entered != ENTERED_ENTERED)
            continue;

        cid = ent->client->resp.clientid;
        if (cid < 0 || cid >= q_countof(p_acc))
            continue;
        Q_strlcpy(p_acc[cid].netname, ent->client->pers.netname,
                  sizeof(p_acc[cid].netname));
        p_acc[cid].dgiven = 0;
        p_acc[cid].dtaken = 0;
        for (j = 0; j < 11; j++) {
            p_acc[cid].shots[j] = 0;
            p_acc[cid].hits[j] = 0;
            p_acc[cid].given[j] = 0;
            p_acc[cid].taken[j] = 0;
        }
    }
}

// gamex86.dll: 1002A762..1002A83E
// gamei386.so: 00050238..000502DB
void OSP_setSingleAccuracy(edict_t *ent)
{
    int         pid;
    int         i;

    pid = ent->client->resp.clientid;
    if (pid < 0 || pid >= q_countof(p_acc))
        return;
    Q_strlcpy(p_acc[pid].netname, ent->client->pers.netname,
              sizeof(p_acc[pid].netname));
    p_acc[pid].dgiven = 0;
    p_acc[pid].dtaken = 0;
    for (i = 0; i < 11; i++) {
        p_acc[pid].shots[i] = 0;
        p_acc[pid].hits[i] = 0;
        p_acc[pid].given[i] = 0;
        p_acc[pid].taken[i] = 0;
    }
}

// Stuff a "record <name>" into every client that asked for a demo -- a referee
// through osp_e39c and demo_referee, a player through resp.entered and
// demo_player.  The name carries the players or the two team names, the
// demo_tag, the map and the date, and is then filtered down to what a
// filesystem will take.  In 1v1 a player's demo is named after the OPPONENT,
// which is what the idx[0] == i test picks.
// Two faults are the target's own: name[] holds two entries but the collect
// loop stops at three, and idx[2] spills into the date buffer (harmless,
// since date is filled afterwards).
// gamex86.dll: 1002A83E..1002AE2A
// gamei386.so: 000502DC..000508AD
void OSP_startDemos(void)
{
    char        name[2][16] = { "", "" };
    char        wbuf[MAX_STRING_CHARS];
    char        clean[MAX_STRING_CHARS];
    char        tstr[128];
    int         cids[2] = { -1, -1 };
    int         i;
    int         index;
    // <INVENTED NAME>: separate from `chars` below.
    int         found;
    int         chars;
    int         c;
    edict_t     *ent;
    gclient_t   *cl;

    found = 0;

    if (m_mode == 3) {
        for (i = 0; i < game.maxclients; i++) {
            ent = g_edicts + i + 1;

            if (!ent->inuse || !ent->client ||
                ent->client->resp.entered != 1)
                continue;

            cids[found] = i;
            Q_strlcpy(name[found], ent->client->pers.netname, sizeof(name[0]));

            if (++found == 2)
                break;
        }
    }

    OSP_Stats_DateString(tstr, sizeof(tstr));

    for (i = 0; i < game.maxclients; i++) {
        ent = g_edicts + i + 1;

        if (!ent->inuse || !ent->client || (ent->flags & FL_OSP_NOCMD))
            continue;

        cl = ent->client;

        if (ent->osp_e39c == 1 && (int)demo_referee->value) {
            if (m_mode == 2)
                Q_snprintf(wbuf, sizeof(wbuf), "REF%s-%s-%s-%s-%s-%s",
                        cl->pers.netname, teams[0].netname,
                        teams[1].netname, demo_tag->string, level.mapname,
                        tstr);
            else if (m_mode == 3)
                Q_snprintf(wbuf, sizeof(wbuf), "REF%s-%s-%s-%s-%s-%s",
                        cl->pers.netname, name[0], name[1],
                        demo_tag->string, level.mapname, tstr);
            else
                Q_snprintf(wbuf, sizeof(wbuf), "REF%s-%s-%s-%s", cl->pers.netname,
                        demo_tag->string, level.mapname, tstr);

            for (index = 0; index < sizeof(clean); index++)
                clean[index] = 0;

            for (index = 0, chars = 0;
                 wbuf[index] && chars < sizeof(clean) - 1; index++) {
                c = wbuf[index];
                if (c == '<' || c == '>' || c == '\\' || c == '/' ||
                    c == '*' || c == '&' || c == '?' || c == '|' ||
                    c == ' ' || c == ':' || c == ';' || c == '"' ||
                    c == '$' || (byte)c < 0x20)
                    continue;

                clean[chars] = wbuf[index];
                chars++;
            }

            Q_snprintf(wbuf, sizeof(wbuf), "record %s\n", clean);
            cl->resp.osp_r234 = 1;
            gi.WriteByte(svc_stufftext);
            gi.WriteString(wbuf);
            gi.unicast(ent, true);
        } else if (cl->resp.entered == 1 && (int)demo_player->value) {
            if (m_mode == 2)
                Q_snprintf(wbuf, sizeof(wbuf), "%s-%s-%s-%s-%s-%s", cl->pers.netname,
                        teams[0].netname, teams[1].netname, demo_tag->string,
                        level.mapname, tstr);
            else if (m_mode == 3) {
                if (i == cids[0])
                    Q_snprintf(wbuf, sizeof(wbuf), "%s-%s-%s-%s-%s",
                            cl->pers.netname, name[1],
                            demo_tag->string, level.mapname, tstr);
                else
                    Q_snprintf(wbuf, sizeof(wbuf), "%s-%s-%s-%s-%s",
                            cl->pers.netname, name[0],
                            demo_tag->string, level.mapname, tstr);
            } else
                Q_snprintf(wbuf, sizeof(wbuf), "%s-%s-%s-%s", cl->pers.netname,
                        demo_tag->string, level.mapname, tstr);

            for (index = 0; index < sizeof(clean); index++)
                clean[index] = 0;

            for (index = 0, chars = 0;
                 wbuf[index] && chars < sizeof(clean) - 1; index++) {
                c = wbuf[index];
                if (c == '<' || c == '>' || c == '\\' || c == '/' ||
                    c == '*' || c == '&' || c == '?' || c == '|' ||
                    c == ' ' || c == ':' || c == ';' || c == '"' ||
                    c == '$' || (byte)c < 0x20)
                    continue;

                clean[chars] = wbuf[index];
                chars++;
            }

            Q_snprintf(wbuf, sizeof(wbuf), "record %s\n", clean);
            cl->resp.osp_r234 = 1;
            gi.WriteByte(svc_stufftext);
            gi.WriteString(wbuf);
            gi.unicast(ent, true);
        }
    }
}

// gamex86.dll: 1002AE2A..1002B02E
// gamei386.so: 000508B0..00050AD6
void OSP_warmupItems(edict_t *ent)
{
    const gitem_t   *curitem;
    int         j;

    ent->client->pers.health = (int)warmup_health->value;
    ent->client->pers.max_health = (int)warmup_health->value;

    for (j = 0; j < game.num_items; j++) {
        curitem = &itemlist[j];
        if (!curitem->pickup)
            continue;
        if (!(curitem->flags & IT_WEAPON))
            continue;
        if (!strcmp(curitem->pickup_name, "BFG10K"))
            continue;
        ent->client->pers.inventory[j]++;
    }

    for (j = 0; j < game.num_items; j++) {
        curitem = &itemlist[j];
        if (!curitem->pickup)
            continue;
        if (!(curitem->flags & IT_AMMO))
            continue;
        Add_Ammo(ent, curitem, 1000);
    }

    curitem = FindItem("Jacket Armor");
    ent->client->pers.inventory[ITEM_INDEX(curitem)] = 0;
    curitem = FindItem("Combat Armor");
    ent->client->pers.inventory[ITEM_INDEX(curitem)] = 0;
    curitem = FindItem("Body Armor");
    ent->client->pers.inventory[ITEM_INDEX(curitem)] = (int)warmup_armor->value;
    curitem = FindItem("Railgun");
    ent->client->pers.selected_item = ITEM_INDEX(curitem);
    ent->client->pers.weapon = curitem;
}

// gamex86.dll: 1002B02E..1002B099
// gamei386.so: 00050AD8..00050B4A
void OSP_closeMenus(void)
{
    edict_t     *ent;
    int         i;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client || !ent->client->inmenu)
            continue;

        PMenu_Close(ent);
    }
}

// gamex86.dll: 1002B099..1002B0FE
// gamei386.so: 00050B4C..00050BB7
void OSP_serverbotsRemove(void)
{
    edict_t     *ent;
    int         i;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !(ent->flags & FL_OSP_NOCMD))
            continue;
        BotDestroy(ent);
    }
}

// gamex86.dll: 1002B0FE..1002B14C
// gamei386.so: 00050BB8..00050C48
void OSP_saveClient(edict_t *ent)
{
    if (ent->client->resp.clientid < 0 ||
        ent->client->resp.clientid >= q_countof(saved_clients))
        return;

    memcpy(&saved_clients[ent->client->resp.clientid],
           &game.clients[ent - g_edicts - 1], sizeof(gclient_t));
}

// Empties the slot that OSP_saveClient filled for this player.
void OSP_forgetClient(edict_t *ent)
{
    if (ent->client->resp.clientid < 0 ||
        ent->client->resp.clientid >= q_countof(saved_clients))
        return;

    saved_clients[ent->client->resp.clientid].resp.osp_r018 = 12345678;
}

// A reconnecting player gets their old gclient_t back if saved_clients[] still
// holds one under the same name.  resp.osp_r018 is the cookie that says the
// slot is real -- 0 and 12345678 are both "empty" (OSP_clearClients writes the
// latter).  resp.osp_r210 is the "was recovered" flag.  It survives only while a
// match is running, and in 1v1 only if nobody has taken their slot.
// gamex86.dll: 1002B14C..1002B2BE
// gamei386.so: 00050C48..00050DE8
void OSP_recoverClient(edict_t *ent, char *userinfo)
{
    char        *name;
    int         n;

    ent->client->resp.osp_r210 = 0;
    ent->client->resp.osp_r018 = 0;
    ent->client->resp.clientid = -1;

    name = Info_ValueForKey(userinfo, "name");

    if (!level.intermission_framenum) {
        for (n = 0; n < min(maxconn_clients, q_countof(saved_clients)); n++) {
            gclient_t   *saved = &saved_clients[n];

            if (saved->resp.osp_r214[0] &&
                !Q_stricmp(name, saved->resp.osp_r214) &&
                saved->resp.osp_r018 &&
                saved->resp.osp_r018 != 12345678) {
                saved->resp.osp_r210 = 1;
                memcpy(&game.clients[ent - g_edicts - 1], &saved_clients[n],
                       sizeof(gclient_t));
                break;
            }
        }
    }

    // v2.75 passed the search loop's index here, which is a client number,
    // not a team.  The team they come back to is resp.osp_r2cc.  resp.team is 2
    // in every saved record, and asking about that one let nobody back into a
    // duel while somebody was watching it.
    if (sync_stat < 4 ||
        (ent->client->resp.osp_r210 && m_mode == 3 &&
         OSP_teamCount(ent->client->resp.osp_r2cc)))
        ent->client->resp.osp_r210 = 0;
}

// Whether somebody else has this number, in the game or still loading.
static bool OSP_clientIDTaken(int id, const gclient_t *self)
{
    int         i;

    for (i = 0; i < game.maxclients; i++) {
        if (game.clients + i != self && game.clients[i].pers.connected &&
            game.clients[i].resp.clientid == id)
            return true;
    }
    return false;
}

// The client-id allocator: hands out `maxconn_clients` and bumps it.  When all numbers
// have been used on a level, the one that nobody has had for the longest time is next.
// gamex86.dll: 1002B2BE..1002B2FD
// gamei386.so: 00050DE8..00050E25
void OSP_giveClientID(edict_t *ent)
{
    // v2.75 let the counter reach 128 and then handed that out for every further
    // client, one past saved_clients[]'s last element.  Then everybody from the 128th
    // on had number 127: whoever voted to kick one of them kicked them all, and they
    // had one line for their accuracy.
    int         n;
    int         id;

    for (n = 0; n < q_countof(saved_clients); n++) {
        id = maxconn_clients++ % q_countof(saved_clients);
        if (!OSP_clientIDTaken(id, ent->client))
            break;
    }

    // What is kept there belongs to whoever had the number before.
    saved_clients[id].resp.osp_r018 = 12345678;
    ent->client->resp.clientid = id;
}

// gamex86.dll: 1002B2FD..1002B345
// gamei386.so: 00050E28..00050E6C
void OSP_clearClients(void)
{
    int         i;

    for (i = 0; i < q_countof(saved_clients); i++) {
        saved_clients[i].resp.osp_r214[0] = 0;
        saved_clients[i].resp.osp_r018 = 12345678;
    }

    // Whoever was coming back and is still loading has missed it, and arrives like anybody
    // else.  The flag is 0 for everybody in the level.
    for (i = 0; i < game.maxclients; i++)
        game.clients[i].resp.osp_r210 = 0;
}

// The port that this server is on.  Q2PRO has it in net_port, and tells us in `port`
// only when the first level has been loaded.  v2.75 asked there: that level's high
// scores were read from the folder of another port, and when it was over, the right
// one got them back without those that it had.
int OSP_serverPort(void)
{
    cvar_t      *port;

    port = gi.cvar("net_port", NULL, 0);
    if (!port)
        port = gi.cvar("port", "27910", CVAR_SERVERINFO | CVAR_NOSET);
    return (int)port->value;
}

// gamex86.dll: 1002B345..1002B3D8
// gamei386.so: 00050E6C..00050F1C
void OSP_consoleStamp(void)
{
    time_t      t;
    char        tmp[32];
    struct tm   *tm;

    time(&t);
    tm = localtime(&t);
    Q_snprintf(tmp, sizeof(tmp), "%.19s", tm ? asctime(tm) : "");
    gi.dprintf("[ SERVERTIME (port %d) : %s ]\n", OSP_serverPort(), tmp);
    if (server_log)
        OSP_logAdminLog("Date: %s", tmp);
}

// Everything behind a command, for a name that may have spaces in it.  The engine leaves the
// quotes around it, and v2.75 then looked for somebody who had them in their name.
char *OSP_args(void)
{
    static char text[MAX_STRING_CHARS];

    Q_strlcpy(text, gi.args(), sizeof(text));
    return COM_StripQuotes(text);
}

// Look a player up by name first and by client id second.  "0" and "00" have
// to be tested explicitly because Q_atoi() cannot tell them from a failed parse.
// gamex86.dll: 1002B3D8..1002B4EA
// gamei386.so: 00050F1C..00051035
edict_t *OSP_findPlayer(const char *name)
{
    edict_t     *ent;
    int         i;
    int         pid;

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client ||
            Q_stricmp(ent->client->pers.netname, name))
            continue;

        return ent;
    }

    // v2.75 took the number that a name begins with: with "3vil" gone, `r_kick 3vil` was
    // for whoever had number 3.
    if (!COM_IsUint(name))
        return NULL;
    pid = Q_atoi(name);

    for (i = 1; i <= game.maxclients; i++) {
        ent = g_edicts + i;
        if (!ent->inuse || !ent->client ||
            ent->client->resp.clientid != pid)
            continue;

        return ent;
    }
    return NULL;
}

// Build the "what is switched on" line the scoreboard header shows, and push
// it into the match_info cvar.
// gamex86.dll: 1002B4EA..1002B5DD
// gamei386.so: 00051038..0005117B
void OSP_setFeatures(void)
{
    char        buf[1024];

    buf[0] = 0;
    if (rune_stat)
        Q_strlcat(buf, "Runes", sizeof(buf));

    if ((int)hook_enable->value)
        Q_strlcat(buf, buf[0] ? ", Hook" : "Hook", sizeof(buf));

    if ((int)client_protect->value)
        Q_strlcat(buf, buf[0] ? ", Protection" : "Protection", sizeof(buf));

    if (!buf[0])
        Q_strlcpy(buf, "None", sizeof(buf));

    gi.cvar_set("match_info", buf);
}

// gamex86.dll: 1002B5DD..1002B76C
// gamei386.so: 0005117C..00051350
void OSP_setupAdminLog(void)
{
    cvar_t      *hostname;
    cvar_t      *logmode;
    cvar_t      *adminname;
    char        date[32];
    time_t      now;
    struct tm   *tm;

    hostname = gi.cvar("hostname", "noname", CVAR_SERVERINFO);
    logmode = gi.cvar("server_adminlog", "0", 0);
    adminname = gi.cvar("server_adminname", "serveradmin.log", 0);

    if (server_log) {
        fclose(server_log);
        server_log = NULL;
    }

    if (!(int)logmode->value) {
        gi.dprintf("Local server admin logging disabled.\n");
        return;
    }

    server_log = fopen(adminname->string, "a+");
    if (!server_log) {
        gi.dprintf("Couldn't open admin log \"%s\".\n", adminname->string);
        gi.dprintf("Local server admin logging disabled.\n");
        return;
    }

    gi.dprintf("Admin log for server is \"%s\".\n", adminname->string);
    fprintf(server_log, "-----------------------------------\n");
    fprintf(server_log, "Server: %s [port %d]\n", hostname->string,
            OSP_serverPort());
    time(&now);
    tm = localtime(&now);
    Q_snprintf(date, sizeof(date), "%.19s", tm ? asctime(tm) : "");
    fprintf(server_log, "Date: %s\n", date);
    fflush(server_log);
}

// gamex86.dll: 1002B76C..1002B7DA
// gamei386.so: 00051350..000513B1
void OSP_logAdminLog(char *fmt, ...)
{
    char        text[1024];
    char        *p;
    va_list     argptr;

    if (!server_log)
        return;

    va_start(argptr, fmt);
    vsnprintf(text, sizeof(text), fmt, argptr);
    va_end(argptr);

    // An entry is one line.  Part of it can be what a client has sent, such as a password
    // that is wrong, and with a line break in that anybody could write entries of their own.
    for (p = text; *p; p++)
        if ((byte)*p < ' ' || *p == 127)
            *p = '.';

    fprintf(server_log, "%s\n", text);
    fflush(server_log);
}

// Caches the client's dotted-quad (without the port) in edict+0x37c, which is
// what every ban and every admin log line prints.
// gamex86.dll: 1002B7DA..1002B87B
// gamei386.so: 000513B4..0005142F
void OSP_getPlayerAddr(edict_t *ent)
{
    if (ent->osp_e37c[0])
        return;

    // osp_e37c had 32 bytes and osp_e39c -- the referee flag -- is the field
    // right behind it, so an address that did not fit used to hand out
    // referee status.  An IPv6 literal is long enough to do it.
    OSP_plainAddress(ent->osp_e37c, Info_ValueForKey(ent->client->pers.userinfo, "ip"),
                     sizeof(ent->osp_e37c));
}

// A muzzle-flash-channel sound played on the player themselves.  In 1v1 with a
// match running, only players actually in the game make a noise.
// gamex86.dll: 1002B87B..1002B8E7
// gamei386.so: 00051430..000514D8
void OSP_playerAnnounce(edict_t *ent, char sound)
{
    if (m_mode != 3 || sync_stat < 4 ||
        ent->client->resp.entered == ENTERED_ENTERED) {
        gi.WriteByte(svc_muzzleflash);
        gi.WriteShort(ent - g_edicts);
        gi.WriteByte(sound);
        gi.multicast(ent->s.origin, MULTICAST_PVS);
    }
}

// gamex86.dll: 1002B8E7..1002B930
// gamei386.so: 000514D8..0005152F
void OSP_parseArmor(void)
{
    OSP_parseString(armor_jacket->string, &jacketarmor_info);
    OSP_parseString(armor_combat->string, &combatarmor_info);
    OSP_parseString(armor_body->string, &bodyarmor_info);
}

// Split "base max normal energy" into a gitem_armor_t.  Note the tokeniser
// copies the WHOLE remaining string into the next 32-byte slot each time round
// and then cuts it at the first space, so tok[3] is what is left over; nothing
// is written unless all four fields were present.
// gamex86.dll: 1002B930..1002BA30
// gamei386.so: 00051530..00051607
void OSP_parseString(const char *str, gitem_armor_t *info)
{
    char        tok[4][32];
    char        *p;
    const char  *s;
    int         n;

    s = str;
    for (n = 0; n < 4; n++) {
        Q_strlcpy(tok[n], s, sizeof(tok[n]));
        p = strchr(tok[n], ' ');
        if (!p) {
            n++;
            break;
        }
        *p = 0;
        p++;
        s = p;
    }

    if (n == 4) {
        info->base_count = Q_atoi(tok[0]);
        info->max_count = Q_atoi(tok[1]);
        info->normal_protection = atof(tok[2]);
        info->energy_protection = atof(tok[3]);
    }
}
