
// g_local.h -- local definitions for game module

#include "shared/shared.h"
#include "shared/list.h"
#include "shared/m_flash.h"

// define GAME_INCLUDE so that game.h does not define the
// short, server-visible gclient_t and edict_t structures,
// because we define the full size ones in this file
//-------------------------------------------------------------
// Gladiator Bot SDK feature switches.
#define BOT                         // Gladiator bot support
#define BOT_IMPORT                  // game import redirection (bl_redirgi.c)
//#define BOT_DEBUG                 // debug lines / bounding boxes
#define TOURNEY                     // this mod's own paths in the SDK

#ifdef BOT
#if defined(WIN32) || defined(_WIN32)
#include <windows.h>
#else
//LINUX?
#endif
#endif
//-------------------------------------------------------------

#define GAME_INCLUDE
#include "shared/game.h"

// The Gladiator Bot SDK's library interface.  No <errno.h> here: bl_main.c
// declares a local spelled `errno`, which needs glibc's macro out of scope.
#include <stdio.h>
#include <time.h>
#include "botlib.h"
#include "bl_debug.h"

// Win32 calls these two by the CRT's own underscored names.  Nothing in the
// code shows it -- an old POSIX name reaches the very same function through an
// OLDNAMES.LIB alias -- but the link does: real's DLL loads LIBCMT's getcwd and
// ftime objects in the linker's FIRST pass over LIBCMT, which only a direct
// reference to _getcwd/_ftime can do, and its Rich header counts three alias
// objects (stricmp, access, mkdir), not five.
#ifdef _WIN32
#define getcwd  _getcwd
#define ftime   _ftime
#endif

// features this game supports
#define G_FEATURES  (GMF_PROPERINUSE|GMF_WANT_ALL_DISCONNECTS|GMF_ENHANCED_SAVEGAMES)

// the "gameversion" client command will print this plus compile date
#define GAMEVERSION "OSP Tourney DM v(2.75)"

// protocol bytes that can be directly added to messages
#define svc_muzzleflash     1
#define svc_muzzleflash2    2
#define svc_temp_entity     3
#define svc_layout          4
#define svc_inventory       5
#define svc_disconnect      7
#define svc_configstring    13
#define svc_stufftext       11

//==================================================================

// view pitching times
#define DAMAGE_TIME     0.5
#define FALL_TIME       0.3

// edict->spawnflags
// these are set with checkboxes on each entity in the map editor
#define SPAWNFLAG_NOT_EASY          BIT(8)
#define SPAWNFLAG_NOT_MEDIUM        BIT(9)
#define SPAWNFLAG_NOT_HARD          BIT(10)
#define SPAWNFLAG_NOT_DEATHMATCH    BIT(11)
#define SPAWNFLAG_NOT_COOP          BIT(12)

// edict->flags
#define FL_FLY                  BIT(0)
#define FL_SWIM                 BIT(1)      // implied immunity to drowining
#define FL_IMMUNE_LASER         BIT(2)
#define FL_INWATER              BIT(3)
#define FL_GODMODE              BIT(4)
#define FL_NOTARGET             BIT(5)
#define FL_IMMUNE_SLIME         BIT(6)
#define FL_IMMUNE_LAVA          BIT(7)
#define FL_PARTIALGROUND        BIT(8)      // not all corners are valid
#define FL_WATERJUMP            BIT(9)      // player jumping out of water
#define FL_TEAMSLAVE            BIT(10)     // not the first on the team
#define FL_NO_KNOCKBACK         BIT(11)
#define FL_POWER_ARMOR          BIT(12)     // power armor (if any) is active
// Gladiator Bot SDK flags.
#define FL_BOT                  BIT(13)     // set when entity is a bot
#define FL_BOTINPUT             BIT(14)     // set when executing bot input
#define FL_OLDORGNOTSET         BIT(15)     // set when oldorigin may not be set
// The mod's own "this client is a bot" flag.  <invented name>.
#define FL_BOTCLIENT            BIT(16)
#define FL_RESPAWN              BIT(31)     // used for item respawning

#define FRAMETIME       0.1

// memory tags to allow dynamic memory to be cleaned up
#define TAG_GAME    765     // clear when unloading the dll
#define TAG_LEVEL   766     // clear when loading a new level

// Two popup-menu layout slots.  <invented names>.
#define STAT_OSP_LAYOUT1        27

// The values of resp.entered.
#define ENTERED_ENTERED         1

#define STAT_RUNE_RESIST        22
#define STAT_RUNE_STRENGTH      23
#define STAT_RUNE_HASTE         24
#define STAT_RUNE_REGEN         25
#define STAT_RUNE_VAMPIRE       26

// The bits of `rune_stat`, the cached `runes_enable` value.  <invented names>.
#define RUNE_RESIST             1
#define RUNE_STRENGTH           2
#define RUNE_HASTE              4
#define RUNE_REGEN              8
#define RUNE_VAMPIRE            16

#define MELEE_DISTANCE  80

#define BODY_QUEUE_SIZE     8

typedef enum {
    DAMAGE_NO,
    DAMAGE_YES,         // will take damage if hit
    DAMAGE_AIM          // auto targeting recognizes this
} damage_t;

typedef enum {
    WEAPON_READY,
    WEAPON_ACTIVATING,
    WEAPON_DROPPING,
    WEAPON_FIRING
} weaponstate_t;

typedef enum {
    AMMO_BULLETS,
    AMMO_SHELLS,
    AMMO_ROCKETS,
    AMMO_GRENADES,
    AMMO_CELLS,
    AMMO_SLUGS
} ammo_t;

//deadflag
#define DEAD_NO                 0
#define DEAD_DYING              1
#define DEAD_DEAD               2
#define DEAD_RESPAWNABLE        3

//range
#define RANGE_MELEE             0
#define RANGE_NEAR              1
#define RANGE_MID               2
#define RANGE_FAR               3

//gib types
#define GIB_ORGANIC             0
#define GIB_METALLIC            1

//monster ai flags
#define AI_STAND_GROUND         BIT(0)
#define AI_TEMP_STAND_GROUND    BIT(1)
#define AI_SOUND_TARGET         BIT(2)
#define AI_LOST_SIGHT           BIT(3)
#define AI_PURSUIT_LAST_SEEN    BIT(4)
#define AI_PURSUE_NEXT          BIT(5)
#define AI_PURSUE_TEMP          BIT(6)
#define AI_HOLD_FRAME           BIT(7)
#define AI_GOOD_GUY             BIT(8)
#define AI_BRUTAL               BIT(9)
#define AI_NOSTEP               BIT(10)
#define AI_DUCKED               BIT(11)
#define AI_COMBAT_POINT         BIT(12)
#define AI_MEDIC                BIT(13)
#define AI_RESURRECTING         BIT(14)

//monster attack state
#define AS_STRAIGHT             1
#define AS_SLIDING              2
#define AS_MELEE                3
#define AS_MISSILE              4

// armor types
#define ARMOR_NONE              0
#define ARMOR_JACKET            1
#define ARMOR_COMBAT            2
#define ARMOR_BODY              3
#define ARMOR_SHARD             4

// power armor types
#define POWER_ARMOR_NONE        0
#define POWER_ARMOR_SCREEN      1
#define POWER_ARMOR_SHIELD      2

// handedness values
#define RIGHT_HANDED            0
#define LEFT_HANDED             1
#define CENTER_HANDED           2

// game.serverflags values
#define SFL_CROSS_TRIGGER_1     BIT(0)
#define SFL_CROSS_TRIGGER_2     BIT(1)
#define SFL_CROSS_TRIGGER_3     BIT(2)
#define SFL_CROSS_TRIGGER_4     BIT(3)
#define SFL_CROSS_TRIGGER_5     BIT(4)
#define SFL_CROSS_TRIGGER_6     BIT(5)
#define SFL_CROSS_TRIGGER_7     BIT(6)
#define SFL_CROSS_TRIGGER_8     BIT(7)
#define SFL_CROSS_TRIGGER_MASK  MASK(8)

// noise types for PlayerNoise
#define PNOISE_SELF             0
#define PNOISE_WEAPON           1
#define PNOISE_IMPACT           2

// edict->movetype values
typedef enum {
    MOVETYPE_NONE,          // never moves
    MOVETYPE_NOCLIP,        // origin and angles change with no interaction
    MOVETYPE_PUSH,          // no clip to world, push on box contact
    MOVETYPE_STOP,          // no clip to world, stops on box contact

    MOVETYPE_WALK,          // gravity
    MOVETYPE_STEP,          // gravity, special edge handling
    MOVETYPE_FLY,
    MOVETYPE_TOSS,          // gravity
    MOVETYPE_FLYMISSILE,    // extra size to monsters
    MOVETYPE_BOUNCE
} movetype_t;

typedef struct {
    int     base_count;
    int     max_count;
    float   normal_protection;
    float   energy_protection;
    int     armor;
} gitem_armor_t;

// gitem_t->flags
#define IT_WEAPON       BIT(0)      // use makes active weapon
#define IT_AMMO         BIT(1)
#define IT_ARMOR        BIT(2)
#define IT_STAY_COOP    BIT(3)
#define IT_KEY          BIT(4)
#define IT_POWERUP      BIT(5)
// The rune item class -- id CTF's own IT_TECH value.
#define IT_RUNE         64

// gitem_t->weapmodel for weapons indicates model index
#define WEAP_BLASTER            1
#define WEAP_SHOTGUN            2
#define WEAP_SUPERSHOTGUN       3
#define WEAP_MACHINEGUN         4
#define WEAP_CHAINGUN           5
#define WEAP_GRENADES           6
#define WEAP_GRENADELAUNCHER    7
#define WEAP_ROCKETLAUNCHER     8
#define WEAP_HYPERBLASTER       9
#define WEAP_RAILGUN            10
#define WEAP_BFG                11

typedef struct gitem_s {
    char        *classname; // spawning name
    bool        (*pickup)(struct edict_s *ent, struct edict_s *other);
    void        (*use)(struct edict_s *ent, const struct gitem_s *item);
    void        (*drop)(struct edict_s *ent, const struct gitem_s *item);
    void        (*weaponthink)(struct edict_s *ent);
    char        *pickup_sound;
    char        *world_model;
    int         world_model_flags;
    char        *view_model;

    // client side info
    char        *icon;
    char        *pickup_name;   // for printing on pickup
    int         count_width;    // number of digits to display by icon

    int         quantity;       // for ammo how much, for weapons how much is used per shot
    char        *ammo;          // for weapons
    int         flags;          // IT_* flags

    int         weapmodel;      // weapon model index (for weapons)

    const void  *info;
    int         tag;

    const char *const   *precaches;     // array of all models, sounds, and images this item will use
} gitem_t;

typedef struct precache_s {
    struct precache_s   *next;
    void                (*func)(void);
} precache_t;

// new game API can be used w/o protocol extensions,
// so this needs to be dynamic
#if USE_NEW_GAME_API
#define PM_TIME_SHIFT   (game.csr.extended ? 0 : 3)
#else
#define PM_TIME_SHIFT   3
#endif

//
// this structure is left intact through an entire game
// it should be initialized at dll load time, and read/written to
// the server.ssv file for savegames
//
typedef struct {
    char        helpmessage1[512];
    char        helpmessage2[512];
    int         helpchanged;    // flash F1 icon if non 0, play sound
                                // and increment only if 1, 2, or 3

    gclient_t   *clients;       // [maxclients]

    // can't store spawnpoint in level, because
    // it would get overwritten by the savegame restore
    char        spawnpoint[512];    // needed for coop respawns

    // store latched cvars here that we want to get at often
    int         maxclients;
    int         maxentities;

    // cross level triggers
    int         serverflags;

    // items
    int         num_items;

    bool        autosaved;

    cs_remap_t  csr;

    precache_t  *precaches;
} game_locals_t;

//
// this structure is cleared as each map is entered
// it is read/written to the level.sav file for savegames
//
typedef struct {
    int         framenum;
    float       time;

    char        level_name[MAX_QPATH];  // the descriptive name (Outer Base, etc)
    char        mapname[MAX_QPATH];     // the server name (base1, etc)
    char        nextmap[MAX_QPATH];     // go here when fraglimit is hit

    // intermission state
    int       intermission_framenum;       // time the intermission was started
    char        *changemap;
    int         exitintermission;
    vec3_t      intermission_origin;
    vec3_t      intermission_angle;

    edict_t     *sight_client;  // changed once each frame for coop games

    edict_t     *sight_entity;
    int         sight_entity_framenum;
    edict_t     *sound_entity;
    int         sound_entity_framenum;
    edict_t     *sound2_entity;
    int         sound2_entity_framenum;

    int         pic_health;

    int         total_secrets;
    int         found_secrets;

    int         total_goals;
    int         found_goals;

    int         total_monsters;
    int         killed_monsters;

    edict_t     *current_entity;    // entity running from G_RunFrame
    int         body_que;           // dead bodies

    int         power_cubes;        // ugly necessity for coop
} level_locals_t;

// spawn_temp_t is only used to hold entity field values that
// can be set from the editor, but aren't actualy present
// in edict_t during gameplay
typedef struct {
    // world vars
    char        *sky;
    float       skyrotate;
    vec3_t      skyaxis;
    char        *nextmap;
    char        *musictrack;

    int         lip;
    int         distance;
    int         height;
    char        *noise;
    float       pausetime;
    char        *item;
    char        *gravity;

    float       minyaw;
    float       maxyaw;
    float       minpitch;
    float       maxpitch;

    // OSP: five more, appended.  The last four are the Gladiator Bot SDK's;
    // `botlib` is this mod's own.
    char        *botlib;
    char        *name;
    char        *skin;
    char        *charfile;
    char        *charname;
} spawn_temp_t;

typedef struct {
    // fixed data
    vec3_t      start_origin;
    vec3_t      start_angles;
    vec3_t      end_origin;
    vec3_t      end_angles;

    int         sound_start;
    int         sound_middle;
    int         sound_end;

    float       accel;
    float       speed;
    float       decel;
    float       distance;

    float       wait;

    // state data
    int         state;
    vec3_t      dir;
    float       current_speed;
    float       move_speed;
    float       next_speed;
    float       remaining_distance;
    float       decel_distance;
    void        (*endfunc)(edict_t *);
} moveinfo_t;

typedef struct {
    void    (*aifunc)(edict_t *self, float dist);
    float   dist;
    void    (*thinkfunc)(edict_t *self);
} mframe_t;

typedef struct {
    int         firstframe;
    int         lastframe;
    const mframe_t  *frame;
    void        (*endfunc)(edict_t *self);
} mmove_t;

typedef struct {
    const mmove_t   *currentmove;
    int         aiflags;
    int         nextframe;
    float       scale;

    void        (*stand)(edict_t *self);
    void        (*idle)(edict_t *self);
    void        (*search)(edict_t *self);
    void        (*walk)(edict_t *self);
    void        (*run)(edict_t *self);
    void        (*dodge)(edict_t *self, edict_t *other, float eta);
    void        (*attack)(edict_t *self);
    void        (*melee)(edict_t *self);
    void        (*sight)(edict_t *self, edict_t *other);
    bool    (*checkattack)(edict_t *self);

    int       pause_framenum;
    int       attack_finished;

    vec3_t      saved_goal;
    int       search_framenum;
    int       trail_framenum;
    vec3_t      last_sighting;
    int         attack_state;
    int         lefty;
    int       idle_framenum;
    int         linkcount;

    int         power_armor_type;
    int         power_armor_power;
} monsterinfo_t;

extern  int     paused;

// OSP rune subsystem.
bool OSP_Pickup_Rune(edict_t *ent, edict_t *other);
void     OSP_Drop_Rune(edict_t *ent, const gitem_t *item);

// The mod's own subsystems.
bool OSP_runesHasHaste(edict_t *ent);
void     OSP_respawnRune(edict_t *ent);
// g_utils.c compares item->use against these two, so they stay external
void Use_Quad(edict_t *ent, const gitem_t *item);
void Use_Invulnerability(edict_t *ent, const gitem_t *item);

// not const: OSP_parseString() rewrites all three from the armor_* cvars
extern gitem_armor_t    jacketarmor_info;
extern gitem_armor_t    combatarmor_info;
extern gitem_armor_t    bodyarmor_info;
void     OSP_packPlayer(edict_t *ent);
void     OSP_seedPlayer(gclient_t *client);
bool OSP_disableItems(edict_t *ent);
// The five `sv <name>` handlers ServerCommand dispatches to.
void     OSP_allready_svcmd(void);
void     OSP_allnotready_svcmd(bool announce);
void     OSP_rmpause_cmd(void);
void     OSP_rstopmatch_cmd(edict_t *ent);
void     OSP_playerlist_svcmd(void);
bool BotCmd(char *cmd, edict_t *ent, int server);
void     PlayerDied(edict_t *ent);
void     PlayerResetGrapple(edict_t *ent);
void     ResetGrapple(edict_t *self);
void     GrappleTouch(edict_t *self, edict_t *other, cplane_t *plane, csurface_t *surf);
void     GrapplePull(edict_t *self);
void     FireGrapple(edict_t *self, vec3_t start, vec3_t dir, int damage, int speed, int effect);
void     GrappleFire(edict_t *ent, const vec3_t g_offset, int damage, int effect);
void     Grapple_Fire(edict_t *ent);
void     OSP_hookAliases(edict_t *ent);
void     G_Spawn_Sparks(int type, const vec3_t pos, const vec3_t dir, const vec3_t org);
void     P_ProjectSource(gclient_t *client, vec3_t point, vec3_t distance, vec3_t forward, vec3_t right, vec3_t result);

// id CTF's grapple tuning, from its g_ctf.h.
#define CTF_GRAPPLE_SPEED               650     // speed of grapple in flight
#define CTF_GRAPPLE_PULL_SPEED          650     // speed player is pulled at

// How many of each rune are loose in the world, indexed by
// `item->quantity - STAT_RUNE_RESIST`.
extern  int     r_count[5];

// The rune spawn pool.
extern  int     rune_spawncount;
extern  edict_t *rune_spawnpoint[50];
// The once-per-map latch OSP_setupRuneSpawn tests and sets.
extern  int     runespawn;
extern  cvar_t  *runes_min;
extern  cvar_t  *runes_flash;
extern  cvar_t  *runes_perplayer;
extern  cvar_t  *runes_resist;
extern  cvar_t  *runes_strength;
extern  cvar_t  *runes_regen_hmax;
extern  cvar_t  *runes_regen_amax;
extern  cvar_t  *runes_vampire;
extern  cvar_t  *runes_vampire_max;

const gitem_t *OSP_What_Rune(edict_t *ent);
void     OSP_runeThink(edict_t *self);
void     OSP_setupRuneSpawn(int delay);
// Recompute the capped `rune_stat` cache from `runes_enable`.  See osp_main.c.
void     OSP_SyncRuneState(void);
int      OSP_runesApplyResistance(edict_t *ent, int damage);
int      OSP_runesApplyStrength(edict_t *ent, int damage);
bool OSP_runesApplyStrengthSound(edict_t *ent);
void     OSP_runesApplyHasteSound(edict_t *ent);
void     OSP_runesApplyRegeneration(edict_t *ent);
bool OSP_runesHasRegeneration(edict_t *ent);
bool OSP_runesHasVampire(edict_t *ent);
void     OSP_runesApplyVampire(edict_t *ent, int damage);
void     OSP_zeroRuneStats(edict_t *ent);
void     OSP_removeRunes(void);
int      OSP_findMinRune(void);
void     OSP_checkMinRunes(void);
bool OSP_checkMaxRunes(void);

// The cached `runes_enable` bitmask; see the RUNE_* bits above.
extern  int     rune_stat;

// The per-player accuracy/damage table behind the accuracy report,
// indexed by client->resp.clientid.  Member names <invented>.  Every update
// site is gated by `sync_stat > 2`.
#define ACC_BLASTER         0
#define ACC_SHOTGUN         1
#define ACC_SSHOTGUN        2
#define ACC_MACHINEGUN      3
#define ACC_CHAINGUN        4
#define ACC_GRENADELAUNCHER 5
#define ACC_ROCKET          6
#define ACC_HYPERBLASTER    7
#define ACC_RAILGUN         8
#define ACC_BFG             9
#define ACC_GRENADE         10

#define MAX_ADDRESS 48          // an IPv6 address has up to 45 characters

typedef struct {
    char    netname[16];        // ClientUserinfoChanged writes[15] = 0
    char    osp_a010[MAX_ADDRESS];  // invented name; copied from ent->osp_e37c
    int     dgiven;
    int     dtaken;
    int     shots[11];
    int     hits[11];
    int     given[11];
    int     taken[11];
} p_acc_t;

// ---------------------------------------------------------------------------
// The mod's logging. Two independent local logs, each its own TU:
//   osp_stats.c -- the JSON-lines game-event / statistics log (`OSP_Stats_*`)
//   stdlog.c    -- the "Standard Log" 1.2 format, with its writer in
//                  sl_write.c
// v2.75's NetGames USA stack (nglog.c, ngmark.c, q2log.c and the RFC 1321 MD5
// reference it used to sign ngWorldStats logs) is gone; osp_stats.h says why.
// ---------------------------------------------------------------------------
extern  int     sl_status;   // 0 = off, 1 = open, 2 = already open
extern  cvar_t  *sl_log_logbots;
extern  cvar_t  *sl_log_style;
extern  cvar_t  *sl_filename;
extern  cvar_t  *sl_log_flush;
extern  cvar_t  *sl_log_method;

int     sl_Logging(game_import_t *import, char *patch);
int     sl_OpenLogFile(game_import_t *import);
void    sl_GameStart(game_import_t *import, level_locals_t level);
void    sl_GameEnd(game_import_t *import, level_locals_t level);
void    sl_WriteStdLogDeath(game_import_t *import, level_locals_t level,
                            edict_t *targ, edict_t *inflictor, edict_t *attacker);
void    sl_WriteStdLogPlayerEntered(game_import_t *import, level_locals_t level,
                                    edict_t *ent);
void    sl_LogPlayerDisconnect(game_import_t *import, level_locals_t level,
                               edict_t *ent);
void    sl_SoftGameEnd(game_import_t *import, level_locals_t level);
void    sl_LogMapName(game_import_t *import, char *mapname);
void    sl_LogGameStart(game_import_t *import, float time);
void    sl_LogVers(game_import_t *import);
void    sl_LogPatch(game_import_t *import, char *patch);
void    sl_LogDate(game_import_t *import);
void    sl_LogTime(game_import_t *import);
void    sl_LogDeathFlags(game_import_t *import, unsigned long flags);
void    sl_LogGameEnd(game_import_t *import, float time);
void    sl_CloseLogFile(void);
void    sl_LogPlayerConnect(game_import_t *import, char *name, int unused,
                            float time);
void    sl_LogPlayerLeft(game_import_t *import, char *name, float time);
void    sl_LogPlayerRename(game_import_t *import, char *oldname, char *newname,
                           float time);
void    sl_LogScore(game_import_t *import, char *player, char *other,
                    char *event, char *weapon, int score, float time, int ping);
void    sl_logWrite(char *line);

// The two teams.  Each carries its name twice: plain, and with 0x80 added to
// every byte, which is how Quake II's charset renders it green.
typedef struct {
    char    netname[32];
    char    greenname[32];      // <INVENTED NAME>
    char    skin[128];
    byte    osp_m0c0[32];
    char    joincode[16];       // <INVENTED NAME>
    int     osp_m0f0;
    int     osp_m0f4;           // non-zero = team is locked
    int     osp_m0f8;           // the team's frag total
    int     osp_m0fc;
    int     osp_m100;
    int     osp_m104;
    int     osp_m108;
    int     osp_m10c;
    int     osp_m110;           // last frag total pushed to the clients
    int     osp_m114;
    int     osp_m118;           // the fraglimit that went with it
    int     osp_m11c;
    int     osp_m120;
    int     osp_m124;
} team_t;

extern  team_t  teams[2];

const char *OSP_teamNameFor(int team);
void OSP_stripStuffChars(char *s);

extern  int     sync_stat;
extern  int     active_clients;
extern  int     start_count;
extern  p_acc_t p_acc[256];
p_acc_t *OSP_accuracyOf(const edict_t *ent);

extern  game_locals_t   game;
extern  level_locals_t  level;
extern  game_import_t   gi;
extern  game_export_t   globals;
extern  spawn_temp_t    st;

extern  int sm_meat_index;

//extern  int jacket_armor_index;
//extern  int combat_armor_index;
//extern  int body_armor_index;

// means of death
#define MOD_UNKNOWN         0
#define MOD_BLASTER         1
#define MOD_SHOTGUN         2
#define MOD_SSHOTGUN        3
#define MOD_MACHINEGUN      4
#define MOD_CHAINGUN        5
#define MOD_GRENADE         6
#define MOD_G_SPLASH        7
#define MOD_ROCKET          8
#define MOD_R_SPLASH        9
#define MOD_HYPERBLASTER    10
#define MOD_RAILGUN         11
#define MOD_BFG_LASER       12
#define MOD_BFG_BLAST       13
#define MOD_BFG_EFFECT      14
#define MOD_HANDGRENADE     15
#define MOD_HG_SPLASH       16
#define MOD_WATER           17
#define MOD_SLIME           18
#define MOD_LAVA            19
#define MOD_CRUSH           20
#define MOD_TELEFRAG        21
#define MOD_FALLING         22
#define MOD_SUICIDE         23
#define MOD_HELD_GRENADE    24
#define MOD_EXPLOSIVE       25
#define MOD_BARREL          26
#define MOD_BOMB            27
#define MOD_EXIT            28
#define MOD_SPLASH          29
#define MOD_TARGET_LASER    30
#define MOD_TRIGGER_HURT    31
#define MOD_HIT             32
#define MOD_TARGET_BLASTER  33
// Not id CTF's 34.
#define MOD_GRAPPLE         42
#define MOD_FRIENDLY_FIRE   BIT(31)

extern  int meansOfDeath;

extern  edict_t         *g_edicts;

#define FOFS(x) q_offsetof(edict_t, x)
#define STOFS(x) q_offsetof(spawn_temp_t, x)
#define LLOFS(x) q_offsetof(level_locals_t, x)
#define GLOFS(x) q_offsetof(game_locals_t, x)
#define CLOFS(x) q_offsetof(gclient_t, x)

#define random()    frand()
#define crandom()   crand()

extern  cvar_t  *maxentities;
extern  cvar_t  *deathmatch;
extern  cvar_t  *coop;
extern  cvar_t  *dmflags;
extern  cvar_t  *skill;
extern  cvar_t  *fraglimit;
extern  cvar_t  *timelimit;
extern  cvar_t  *password;
// baseq2 cvars Q2PRO's InitGame registers.  tourney has its own observer and
// map-rotation systems, so nothing here reads them -- they are kept because
// they still show up in serverinfo where a client or a stats tool may look.
extern  cvar_t  *spectator_password;
extern  cvar_t  *needpass;
extern  cvar_t  *maxspectators;
extern  cvar_t  *sv_maplist;
extern  cvar_t  *dedicated;

extern  cvar_t  *filterban;
// Below filterban, not vanilla's spot above dedicated: g_main.c's .comm order
// -- first-DECLARATION order -- shows in real's .dynsym as filterban first.
extern  cvar_t  *g_select_empty;

extern  cvar_t  *sv_gravity;
extern  cvar_t  *sv_maxvelocity;

extern  cvar_t  *gun_x, *gun_y, *gun_z;
extern  cvar_t  *sv_rollspeed;
extern  cvar_t  *sv_rollangle;

extern  cvar_t  *run_pitch;
extern  cvar_t  *run_roll;
extern  cvar_t  *bob_up;
extern  cvar_t  *bob_pitch;
extern  cvar_t  *bob_roll;

extern  cvar_t  *sv_cheats;
extern  cvar_t  *maxclients;
// The mod's own cvars, declared as the vanilla-derived files come to need them.
extern  cvar_t  *camera_depth;
extern  cvar_t  *client_hud;
extern  cvar_t  *damage_railgun;
extern  cvar_t  *match_type;
extern  cvar_t  *hook_enable;
extern  cvar_t  *client_protect;
extern  cvar_t  *team_hurtteam;
extern  cvar_t  *team_hurtself;
extern  cvar_t  *fast_minpbound;
extern  cvar_t  *fast_maxpbound;
extern  cvar_t  *fast_respawn;
extern  cvar_t  *stats_logallpickups;
extern  cvar_t  *hook_initdamage;
extern  cvar_t  *numgibs;

extern  cvar_t  *flood_msgs;
extern  cvar_t  *flood_persecond;
extern  cvar_t  *flood_waitdelay;

extern  cvar_t  *sv_features;

#define world   (&g_edicts[0])

// item spawnflags
#define ITEM_TRIGGER_SPAWN      BIT(0)
#define ITEM_NO_TOUCH           BIT(1)
// 6 bits reserved for editor flags
// 8 bits used as power cube id bits for coop games
#define DROPPED_ITEM            BIT(16)
#define DROPPED_PLAYER_ITEM     BIT(17)
#define ITEM_TARGETS_USED       BIT(18)

//
// fields are needed for spawning from the entity string
// and saving / loading games
//
typedef enum {
    F_BAD,
    F_BYTE,
    F_SHORT,
    F_INT,
    F_BOOL,
    F_FLOAT,
    F_LSTRING,          // string on disk, pointer in memory, TAG_LEVEL
    F_GSTRING,          // string on disk, pointer in memory, TAG_GAME
    F_ZSTRING,          // string on disk, string in memory
    F_VECTOR,
    F_ANGLEHACK,
    F_EDICT,            // index on disk, pointer in memory
    F_ITEM,             // index on disk, pointer in memory
    F_CLIENT,           // index on disk, pointer in memory
    F_FUNCTION,
    F_POINTER,
    F_IGNORE
} fieldtype_t;

extern const gitem_t    itemlist[];

//
// g_cmds.c
//
void Cmd_Help_f(edict_t *ent);
void Cmd_Score_f(edict_t *ent);
void ClientCommand(edict_t *ent);

//
// g_items.c
//
void PrecacheItem(const gitem_t *it);
void InitItems(void);
void SetItemNames(void);
const gitem_t *FindItem(const char *pickup_name);
const gitem_t *FindItemByClassname(const char *classname);
#define ITEM_INDEX(x) ((x)-itemlist)
edict_t *Drop_Item(edict_t *ent, const gitem_t *item);
void SetRespawn(edict_t *ent, float delay);
void ChangeWeapon(edict_t *ent);
void SpawnItem(edict_t *ent, const gitem_t *item);
void Think_Weapon(edict_t *ent);
int ArmorIndex(edict_t *ent);
int PowerArmorType(edict_t *ent);
const gitem_t *GetItemByIndex(int index);
bool Add_Ammo(edict_t *ent, const gitem_t *item, int count);
void Touch_Item(edict_t *ent, edict_t *other, cplane_t *plane, csurface_t *surf);

//
// g_utils.c
//
bool    KillBox(edict_t *ent);
void    G_ProjectSource(const vec3_t point, const vec3_t distance, const vec3_t forward, const vec3_t right, vec3_t result);
edict_t *G_Find(edict_t *from, int fieldofs, char *match);
edict_t *findradius(edict_t *from, vec3_t org, float rad);
edict_t *G_PickTarget(char *targetname);
void    G_UseTargets(edict_t *ent, edict_t *activator);
void    G_SetMovedir(vec3_t angles, vec3_t movedir);

void    G_InitEdict(edict_t *e);
edict_t *G_Spawn(void);
void    G_FreeEdict(edict_t *e);

void    G_TouchTriggers(edict_t *ent);

char    *G_CopyString(char *in);

float vectoyaw(vec3_t vec);
void vectoangles(vec3_t vec, vec3_t angles);

//
// g_combat.c
//
bool OnSameTeam(edict_t *ent1, edict_t *ent2);
bool CanDamage(edict_t *targ, edict_t *inflictor);
void T_Damage(edict_t *targ, edict_t *inflictor, edict_t *attacker, const vec3_t dir, vec3_t point, const vec3_t normal, int damage, int knockback, int dflags, int mod);
void T_RadiusDamage(edict_t *inflictor, edict_t *attacker, float damage, edict_t *ignore, float radius, int mod);

// damage flags
#define DAMAGE_RADIUS           BIT(0)  // damage was indirect
#define DAMAGE_NO_ARMOR         BIT(1)  // armour does not protect from this damage
#define DAMAGE_ENERGY           BIT(2)  // damage is from an energy based weapon
#define DAMAGE_NO_KNOCKBACK     BIT(3)  // do not affect velocity, just view angles
#define DAMAGE_BULLET           BIT(4)  // damage is from a bullet (used for ricochets)
#define DAMAGE_NO_PROTECTION    BIT(5)  // armor, shields, invulnerability, and godmode have no effect

#define DEFAULT_BULLET_HSPREAD  300
#define DEFAULT_BULLET_VSPREAD  500
#define DEFAULT_SHOTGUN_HSPREAD 1000
#define DEFAULT_SHOTGUN_VSPREAD 500
#define DEFAULT_DEATHMATCH_SHOTGUN_COUNT    12
#define DEFAULT_SHOTGUN_COUNT   12
#define DEFAULT_SSHOTGUN_COUNT  20

//
// g_monster.c
//
void monster_fire_bullet(edict_t *self, vec3_t start, vec3_t dir, int damage, int kick, int hspread, int vspread, int flashtype);
void monster_fire_shotgun(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int kick, int hspread, int vspread, int count, int flashtype);
void monster_fire_blaster(edict_t *self, vec3_t start, vec3_t dir, int damage, int speed, int flashtype, int effect);
void monster_fire_grenade(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int speed, int flashtype);
void monster_fire_rocket(edict_t *self, vec3_t start, vec3_t dir, int damage, int speed, int flashtype);
void monster_fire_railgun(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int kick, int flashtype);
void monster_fire_bfg(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int speed, int kick, float damage_radius, int flashtype);
void M_droptofloor(edict_t *ent);
void monster_think(edict_t *self);
void walkmonster_start(edict_t *self);
void swimmonster_start(edict_t *self);
void flymonster_start(edict_t *self);
void AttackFinished(edict_t *self, float time);
void monster_death_use(edict_t *self);
void M_CatagorizePosition(edict_t *ent);
bool M_CheckAttack(edict_t *self);
void M_FlyCheck(edict_t *self);
void M_CheckGround(edict_t *ent);

//
// g_misc.c
//
void ThrowHead(edict_t *self, char *gibname, int damage, int type);
void ThrowClientHead(edict_t *self, int damage);
void ThrowGib(edict_t *self, char *gibname, int damage, int type);
void BecomeExplosion1(edict_t *self);

#define CLOCK_MESSAGE_SIZE  16
void func_clock_think(edict_t *self);
void func_clock_use(edict_t *self, edict_t *other, edict_t *activator);

//
// g_ai.c
//
void AI_SetSightClient(void);

void ai_stand(edict_t *self, float dist);
void ai_move(edict_t *self, float dist);
void ai_walk(edict_t *self, float dist);
void ai_turn(edict_t *self, float dist);
void ai_run(edict_t *self, float dist);
void ai_charge(edict_t *self, float dist);
int range(edict_t *self, edict_t *other);

bool FindTarget(edict_t *self);
void FoundTarget(edict_t *self);
bool infront(edict_t *self, edict_t *other);
bool visible(edict_t *self, edict_t *other);
bool FacingIdeal(edict_t *self);

//
// g_weapon.c
//
void ThrowDebris(edict_t *self, char *modelname, float speed, vec3_t origin);
// fire_hit is gone with the monster melee code -- see g_weapon.c.
void fire_bullet(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int kick, int hspread, int vspread, int mod);
void fire_shotgun(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int kick, int hspread, int vspread, int count, int mod);
void fire_blaster(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int speed, int effect, bool vhyper);
void fire_grenade(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int speed, float timer, float damage_radius);
void fire_grenade2(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int speed, float timer, float damage_radius, bool held);
void fire_rocket(edict_t *self, vec3_t start, vec3_t dir, int damage, int speed, float damage_radius, int radius_damage);
void fire_rail(edict_t *self, vec3_t start, vec3_t aimdir, int damage, int kick);
void fire_bfg(edict_t *self, vec3_t start, vec3_t dir, int damage, int speed, float damage_radius);

//
// p_trail.c
//
void PlayerTrail_Init(void);
void PlayerTrail_Add(vec3_t spot);
void PlayerTrail_New(vec3_t spot);
edict_t *PlayerTrail_PickFirst(edict_t *self);
edict_t *PlayerTrail_PickNext(edict_t *self);
edict_t *PlayerTrail_LastSpot(void);

//
// p_client.c
//
void respawn(edict_t *ent);
void BeginIntermission(edict_t *targ);
void InitClientPersistant(gclient_t *client, bool full);
void InitBodyQue(void);
void ClientBeginServerFrame(edict_t *ent);
void ClientBegin(edict_t *ent);
qboolean ClientConnect(edict_t *ent, char *userinfo);
void ClientDisconnect(edict_t *ent);
void ClientThink(edict_t *ent, usercmd_t *ucmd);
void ClientUserinfoChanged(edict_t *ent, char *userinfo);
void SaveClientData(void);
void FetchClientEntData(edict_t *ent);
void player_pain(edict_t *self, edict_t *other, float kick, int damage);
void player_die(edict_t *self, edict_t *inflictor, edict_t *attacker, int damage, vec3_t point);

//
// g_svcmds.c
//
void    ServerCommand(void);
bool SV_FilterPacket(char *from);

//
// p_view.c
//
void ClientEndServerFrame(edict_t *ent);

//
// p_hud.c
//
void MoveClientToIntermission(edict_t *client);
void BeginIntermission(edict_t *targ);
void G_SetStats(edict_t *ent);
void G_SetSpectatorStats(edict_t *ent);
void G_CheckChaseStats(edict_t *ent);
void ValidateSelectedItem(edict_t *ent);
void DeathmatchScoreboardMessage(edict_t *client, edict_t *killer);
// static in baseq2 now, but tourney calls all three from its own files
void DeathmatchScoreboard(edict_t *ent);
void Cmd_InvUse_f(edict_t *ent);
void Cmd_Kill_f(edict_t *ent);
void EndDMLevel(void);

//
// p_weapon.c
//
void PlayerNoise(edict_t *who, vec3_t where, int type);

//
// m_move.c
//
bool M_CheckBottom(edict_t *ent);
bool M_walkmove(edict_t *ent, float yaw, float dist);
void M_MoveToGoal(edict_t *ent, float dist);
void M_ChangeYaw(edict_t *ent);

//
// g_phys.c
//
void G_RunEntity(edict_t *ent);

//
// g_chase.c
//
void UpdateChaseCam(edict_t *ent);
void ChaseNext(edict_t *ent);
void ChasePrev(edict_t *ent);
void GetChaseTarget(edict_t *ent);

//
// g_spawn.c
//
void G_AddPrecache(void (*func)(void));
void G_RefreshPrecaches(void);
void ED_CallSpawn(edict_t *ent);
void SpawnEntities(const char *mapname, const char *entities, const char *spawnpoint);

//
// g_save.c
//
void WriteGame(const char *filename, qboolean autosave);
void ReadGame(const char *filename);
void WriteLevel(const char *filename);
void ReadLevel(const char *filename);

//============================================================================

// client_t->anim_priority
#define ANIM_BASIC      0       // stand / run
#define ANIM_WAVE       1
#define ANIM_JUMP       2
#define ANIM_PAIN       3
#define ANIM_ATTACK     4
#define ANIM_DEATH      5
#define ANIM_REVERSE    6

// client data that stays across multiple level loads
typedef struct {
    char        userinfo[MAX_INFO_STRING];

    // OSP: 16 bytes more than vanilla.  The netname is carried twice: plain,
    // and with 0x80 added to every byte (green).  `greenname` is <invented>.
    char        netname[16];
    char        greenname[16];

    int         hand;

    bool    connected;  // a loadgame will leave valid entities that
                            // just don't have a connection yet

    // values saved and restored from edicts when changing levels
    int         health;
    int         max_health;
    int         savedFlags;

    int         selected_item;
    int         inventory[MAX_ITEMS];

    // ammo capacities
    int         max_bullets;
    int         max_shells;
    int         max_rockets;
    int         max_grenades;
    int         max_cells;
    int         max_slugs;

    const gitem_t   *weapon;
    const gitem_t   *lastweapon;

    int         power_cubes;    // used for tracking the cubes in coop games
    int         score;          // for calculating total unit score in coop games

    // OSP: `game_helpchanged`/`helpchanged` moved into client_respawn_t.

    // OSP: also a strike counter -- OSP_speedCheat_cmd increments it and
    // OSP_speedDetect tests it against 3.  In the original this was vanilla's
    // `qboolean`, an int-sized enum, so counting worked.  Q2PRO's conversion to
    // C99 `bool` would saturate it at 1 and make the `>= 3` test unreachable,
    // so this one field stays an int.
    int     spectator;          // client is a spectator, and a strike counter
} client_persistant_t;

// OSP: the pop-up menu engine is id's Q2 CTF p_menu.c.  CTF declares these in
// p_menu.h, but p_menu.c includes only g_local.h, so they live here.
enum {
    PMENU_ALIGN_LEFT,
    PMENU_ALIGN_CENTER,
    PMENU_ALIGN_RIGHT
};

typedef struct pmenuhnd_s {
    struct pmenu_s  *entries;
    int             cur;
    int             num;
} pmenuhnd_t;

typedef struct pmenu_s {
    char    *text;
    int     align;
    void    *arg;
    void (*SelectFunc)(edict_t *ent, struct pmenu_s *entry);
} pmenu_t;

// id CTF's grapple states, renumbered 1/2/4.
typedef enum {
    CTF_GRAPPLE_STATE_FLY   = 1,
    CTF_GRAPPLE_STATE_PULL  = 2,
    CTF_GRAPPLE_STATE_HANG  = 4
} grapple_state_t;

void PMenu_Open(edict_t *ent, const pmenu_t *entries, int cur, int num);
void PMenu_Close(edict_t *ent);
void PMenu_Free(edict_t *ent);
void PMenu_UpdateEntry(pmenu_t *entry, const char *text, int align,
                       void (*SelectFunc)(edict_t *ent, struct pmenu_s *entry));
// Re-copy `entries` into this client's private rows.  Every leaf in
// osp_menus.c that restages a table calls it before PMenu_Update(); see
// p_menu.c for why it is silent when no menu is open.
void PMenu_Sync(edict_t *ent, const pmenu_t *entries);
// Compose and write the layout now.  PMenu_Update() is the rate-limited door
// to it, and ClientEndServerFrame is what flushes what that door defers.
void PMenu_Do_Update(edict_t *ent);
void PMenu_Update(edict_t *ent);
void PMenu_Next(edict_t *ent);
void PMenu_Prev(edict_t *ent);
void PMenu_Select(edict_t *ent);

// The mod's pop-up menus.
extern  pmenu_t Team_Menu[18];
extern  pmenu_t RegDM_Menu[18];
extern  pmenu_t AdminMain_Menu[17];
extern  pmenu_t AdminSelect_Menu[17];
extern  pmenu_t Vote_Menu[19];
extern  pmenu_t Vote_Menu2[18];
extern  pmenu_t Bot_Menu[18];
extern  pmenu_t Proposal_Menu[18];
extern  pmenu_t Proposal_Menu2[18];
extern  pmenu_t Help_Menu[18];
extern  pmenu_t Help2_Menu[18];
extern  pmenu_t Help3_Menu[18];
extern  pmenu_t Invite_Menu[18];

extern  int     m_mode;
extern  int     vote_inprogress;
extern  int     match_paused;
extern  int     who_paused;
extern  float   pause_time;
extern  int     item_settings;
// `server_log` is a FILE *, not a cvar.
extern  FILE    *server_log;
extern  cvar_t  *match_strictmode;

bool OSP_botDetect(edict_t *ent, usercmd_t *ucmd);
void     OnBotDetection(edict_t *ent, char *why);
void     OSP_speedCheat_cmd(edict_t *ent);
void     OSP_getPlayerAddr(edict_t *ent);
void     OSP_logAdminLog(char *fmt, ...);
void     OSP_speedDetect(edict_t *ent);
extern  cvar_t  *vote_threshold;

void    OSP_teamMenu(edict_t *ent);
void    OSP_DMMenu(edict_t *ent);
void    OSP_adminMenu(edict_t *ent);
void    OSP_adminSelectMenu(edict_t *ent, pmenu_t *p);
void    OSP_voteMenu(edict_t *ent, pmenu_t *p);
void    OSP_voteMenu2(edict_t *ent, pmenu_t *p);
void    OSP_helpMenu(edict_t *ent, pmenu_t *p);
void    OSP_help2Menu(edict_t *ent, pmenu_t *p);
void    OSP_help3Menu(edict_t *ent, pmenu_t *p);
void    OSP_inviteMenu(edict_t *ent);
int     OSP_updateAdminMenu(edict_t *ent);
void    OSP_updateVoteMenu2(edict_t *ent);
void    OSP_updateProposalMenu(edict_t *ent);
int     OSP_updateInviteMenu(edict_t *ent);
void    OSP_returnMainTeam_menu(edict_t *ent, pmenu_t *p);
void    OSP_returnMainDM_menu(edict_t *ent, pmenu_t *p);
void    OSP_returnMainAdmin_menu(edict_t *ent, pmenu_t *p);
void    OSP_toggleID_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeHUD(edict_t *ent, pmenu_t *p);
void    OSP_changeObserve(edict_t *ent, pmenu_t *p);
void    OSP_changeChase(edict_t *ent, pmenu_t *p);
void    OSP_botMenu(edict_t *ent, pmenu_t *p);
void    OSP_dmReturn_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeMap_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeConfig_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeTime_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeFrag_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeHook_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeRunes_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeKick_menu(edict_t *ent, pmenu_t *p);
void    OSP_changeItems_menu(edict_t *ent, pmenu_t *p);
void    OSP_addSpecificBot_menu(edict_t *ent, pmenu_t *p);
void    OSP_addBots_menu(edict_t *ent, pmenu_t *p);
void    OSP_removeBots_menu(edict_t *ent, pmenu_t *p);
void    OSP_proposeVote_menu(edict_t *ent, pmenu_t *p);
void    OSP_joinTeam_menu(edict_t *ent, pmenu_t *p);
void    OSP_inviteClose_menu(edict_t *ent, pmenu_t *p);
void    OSP_mapAdminSelect_menu(edict_t *ent, pmenu_t *p);
void    OSP_playerAdminSelect_menu(edict_t *ent, pmenu_t *p);
void    OSP_mapAdminChoose(edict_t *ent, pmenu_t *p);
void    OSP_playerAdminChoose(edict_t *ent, pmenu_t *p);
int     OSP_updateInviteMenu(edict_t *ent);
int     OSP_updateAdminMenu(edict_t *ent);
int     OSP_updateAdminSelectMenu(edict_t *ent);
int     OSP_updateTeamMenu(edict_t *ent);
int     OSP_updateDMMenu(edict_t *ent);
void    OSP_updateVoteMenu(edict_t *ent);
void    OSP_updateVoteMenu2(edict_t *ent);
void    OSP_updateBotMenu(edict_t *ent);
void    OSP_updateProposalMenu(edict_t *ent);
void    OSP_updateProposalMenu2(edict_t *ent);
void    OSP_acceptVote_menu(edict_t *ent, pmenu_t *p);
void    OSP_declineVote_menu(edict_t *ent, pmenu_t *p);
void    OSP_menuVotePercent(char *pct, size_t pctsize, char *out,
                            size_t outsize);
void    OSP_voteSummary(char *out, size_t size);
bool    FloodProtect(edict_t *ent);
void    OSP_id_cmd(edict_t *ent);
void    OSP_hud_cmd(edict_t *ent);
void    OSP_yes_cmd(edict_t *ent);
void    OSP_no_cmd(edict_t *ent);
void    OSP_ChaseCam(edict_t *ent);
void    OSP_makeObserver(edict_t *ent);
void    OSP_startObserve(edict_t *ent);
void    OSP_removeChaseCam(edict_t *ent);
bool CameraCmd(edict_t *ent, bool force);
void    CameraThink(edict_t *ent);
void    OSP_votePercent(edict_t *ent);

// The join/leave helpers osp_observe.c and p_camera.c share.
void     EntityListAdd(edict_t *ent);
void     EntityListRemove(edict_t *ent);
void     EntityListMove(edict_t *from, edict_t *to);
bool OSP_1v1AllowJoin(edict_t *ent);
void     OSP_1v1Remove(edict_t *ent, int mode);
bool OSP_addTeamMember(edict_t *ent, int team);
bool OSP_defaultTeam(edict_t *ent);
bool OSP_readdTeamMember(edict_t *ent);
void     OSP_removeTeamMember(edict_t *ent, bool quiet);
void     OSP_observerTeamFrags(edict_t *ent);
void     OSP_checkHalt(int reason);
void     OSP_notready_cmd(edict_t *ent, int quiet);
void     OSP_DoRankSort(void);
int      OSP_CheckReady(void);
void     OSP_deadDropRune(edict_t *ent);

// ---------------------------------------------------------------------------
// The mod's own globals, en masse.
// ---------------------------------------------------------------------------

// id CTF's `loc_t`, unchanged.
typedef struct {
    char    *classname;
    int     priority;
} loc_t;

// osp_maps.c's map queue entry (<INVENTED type name>).  `map` is a realloc'd
// array, one entry per maps.txt line: `<map name> [min players] [max players]`.
typedef struct {
    int     minplayers;
    int     maxplayers;
    int     used;
    char    name[64];
} map_t;

extern  map_t   *map;

int      read_map_entry(FILE *f, char *name, int *lo, int *hi);
int      read_player_entry(FILE *f, char *name, char *pass, char *addr);
void     OSP_loadMaps(void);
void     OSP_loadPlayers(char *filename);
int      OSP_playerAllow(const char *name, char *userinfo, const char *ip);
bool     OSP_addrMatch(const char *addr, const char *entry);
int      OSP_addBan(const char *name, const char *addr);
bool     OSP_removeBan(const char *name, const char *addr);
void     OSP_plainAddress(char *out, const char *ip, size_t size);
void     OSP_listbans(edict_t *ent);
bool OSP_mapExists(edict_t *ent, char *name, bool set);
void     OSP_mapList(edict_t *ent);
extern  int     end_timeout;
extern  int     ot_count;
extern const char   single_statusbar[];
extern const char   dm_statusbar[];
extern const char   dm_statusbar_alt[];
extern const char   team_statusbar[];
extern const char   team_statusbar_alt[];
extern  int     conf_size;
extern  int     blink_on_count;
extern  int     blink_off_count;
extern  cvar_t  *runes_enable;  // 4-byte cvar_t* -- OSP_SyncRuneState derives rune_stat from it
extern  int     old_botcount;   // bl_spawn.c's CheckMinimumPlayers guard; OSP_endClean resets it
extern  int     bots_delaytime;
extern  int     bots_loadstat;
extern  int     client_maxframes;
extern  int     console_stampcount;
extern  int     maxconn_clients;
extern  int     reconn_index;
extern  int     connected_clients;
extern  int     bot_watch;
extern  int     sync_startframe;
extern  float   sync_time;
extern  int     time_update;
extern  int     time_blink;
extern  int     start_suddendeath;
extern  int     vote_frametime;
extern  int     bots_votedin;
extern  int     vote_item;
extern  int     vote_yea;
extern  int     osp_frames;
extern  int     vote_nay;
extern  int     vote_referee;
#define VOTED_YES   1       // resp.osp_r2d8
#define VOTED_NO    2
bool    OSP_hasSay(const edict_t *ent);
void    OSP_endPause(void);
void    OSP_countVotedBots(void);
void    OSP_removeBots(int count, const char *name);
extern  char    wav_file[125];
// The accuracy report's row table: which p_acc_t.shots/hits column each
// printed row names.  Type and member names <INVENTED>.
typedef struct {
    int     index;          // a weapon index into p_acc_t.shots/hits
    char    name[128];
} a_info_t;

extern  a_info_t a_info[10];
extern  int     motd_read;
extern  loc_t   loc_names[23];
extern  int     num_names;
extern  unsigned    map_size;   // unsigned
extern  int     selected_map;
extern  char    conf_info[50][64];
extern  char    conf_name[50][64];
extern  cvar_t  *qualifier_numspots;
extern  p_acc_t o_acc[256];
extern  cvar_t  *allow_id;
extern  cvar_t  *time_remaining;
extern  cvar_t  *start_armortype;
extern  char    old_scores[2048];
extern  cvar_t  *match_features;
extern  cvar_t  *max_shells;
extern  cvar_t  *max_bullets;
extern  cvar_t  *max_cells;
extern  cvar_t  *max_grenades;
// The DLL's COMMON order is first-DECLARATION order inside the compiler's
// hash buckets, so a few relative orders in this block are evidence: real
// declares qualifier_forceskins before max_armor, team_overtime_count before
// start_cells, menu_timestep before weapon_initial, match_readypercent before
// max_rockets, bots_minplayers before warmup_armor, runes_model and runes_max
// after menu_fragstep and warmup_armor, and runes_min ahead of runes_flash ahead
// of demo_tag (above).  Only those orders are measured; the rest is not.
extern  cvar_t  *match_readypercent;
extern  cvar_t  *max_rockets;
extern  cvar_t  *max_slugs;
extern  cvar_t  *max_health;
extern  cvar_t  *qualifier_forceskins;
extern  cvar_t  *max_armor;
extern  cvar_t  *start_armor;
extern  cvar_t  *hook_holdplayertime;
extern  cvar_t  *team_duelrecover;
extern  cvar_t  *match_pausetime;
extern  cvar_t  *console_timestamp;
extern  cvar_t  *nextlevel_click;
extern  cvar_t  *bots_warmuptime;
extern  int     max_items[11];
extern  cvar_t  *team_a_score;
extern  cvar_t  *demo_referee;
extern  cvar_t  *pack_shells;
extern  int     start_items[11];
extern  cvar_t  *pack_cells;
extern  cvar_t  *vote_time;
extern  cvar_t  *client_nomove;
extern  cvar_t  *vote_carryover;
extern  cvar_t  *match_countinfo;
extern  cvar_t  *start_shells;
extern  int     pack_spawn;
extern  int     pack_life;
extern  cvar_t  *vote_bots_max;
extern  cvar_t  *referee_password;
extern  cvar_t  *team_a_hookcolor;
extern  cvar_t  *vote_enable_hook;
extern  cvar_t  *vote_enable_map;
extern  cvar_t  *power_armor_screen;
extern  cvar_t  *team_overtime_time;
extern  cvar_t  *vote_enable_time;
extern  cvar_t  *team_b_name;
extern  cvar_t  *map_halt;
extern  cvar_t  *osp_game;
extern  cvar_t  *vote_config_default;
extern  cvar_t  *demo_tag;
extern  cvar_t  *pack_slugs;
extern  cvar_t  *pack_health;
extern  cvar_t  *pack_grenades;
extern  cvar_t  *client_botdetect;
extern  cvar_t  *team_b_score;
extern  cvar_t  *team_a_skin;
extern  cvar_t  *hook_pullspeed;
extern  cvar_t  *resp_delay;
extern  cvar_t  *match_mode;
extern  char    conf_file[2048];
extern  int     p_order[MAX_CLIENTS];
extern  int     p_ordered;
extern  int     p_claim[2];
extern  cvar_t  *team_idteam;
extern  cvar_t  *bots_minplayers;
extern  cvar_t  *warmup_armor;
extern  cvar_t  *team_b_skin;
extern  cvar_t  *hook_sky;
extern  cvar_t  *vote_countspectators;
extern  cvar_t  *pack_armor;
extern  cvar_t  *bots_autoload;
extern  cvar_t  *bots_botfile;
extern  cvar_t  *bots_noclients;
extern  cvar_t  *client_recover;
extern  cvar_t  *client_fastweap;
extern  cvar_t  *client_maxping;
extern  cvar_t  *vote_enable_bots;
extern  cvar_t  *vote_enable_toggles;
extern  char    default_timelimit[8];
extern  cvar_t  *weapon_have;
extern  cvar_t  *armor_shard;
extern  cvar_t  *match_endinfo;
extern  int     start_weap[11];
extern  cvar_t  *team_nextuptime;
extern  cvar_t  *referee_enable;
extern  char    default_hook[8];
extern  cvar_t  *client_muzzlemode;
extern  char    default_fraglimit[8];
extern  cvar_t  *menu_maxtime;
extern  cvar_t  *power_armor_shield;
extern  cvar_t  *vote_enable_config;
extern  cvar_t  *menu_timestep;
extern  cvar_t  *weapon_initial;
extern  cvar_t  *client_maxrate;
extern  cvar_t  *camera_pitch;
extern  cvar_t  *pack_rockets;
extern  cvar_t  *team_overtime_mode;
extern  cvar_t  *ffa_hurtself;
extern  cvar_t  *vote_enable;
extern  cvar_t  *armor_jacket;
extern  cvar_t  *menu_maxfrag;
extern  cvar_t  *demo_player;
extern  cvar_t  *hook_speed;
extern  cvar_t  *vote_enable_runes;
extern  cvar_t  *team_a_name;
extern  cvar_t  *team_overtime_count;
extern  cvar_t  *start_cells;
extern  cvar_t  *client_maxfps;
extern  cvar_t  *bots_delayload;
extern  cvar_t  *team_b_hookcolor;
extern  cvar_t  *match_countdown;
extern  cvar_t  *match_timeouts;
extern  cvar_t  *start_grenades;
extern  cvar_t  *hook_color;
extern  cvar_t  *team_maxplayers;
extern  cvar_t  *start_health;
extern  cvar_t  *start_bullets;
extern  int     initial_weap;
extern  cvar_t  *start_rockets;
extern  cvar_t  *match_prestartpercent;
extern  cvar_t  *vote_config_defaultname;
extern  cvar_t  *__current_config;
extern  cvar_t  *hook_wait;
extern  cvar_t  *client_deathweapdrop;
extern  char    reconn_player[32];
extern  cvar_t  *warmup_health;
extern  cvar_t  *hook_incdamage;
extern  cvar_t  *nextlevel_lazy;
extern  cvar_t  *armor_combat;
extern  cvar_t  *client_minping;
extern  int     pack_items[11];
extern  cvar_t  *team_recovertime;
extern  cvar_t  *client_infochange;
extern  cvar_t  *menu_fragstep;
extern  cvar_t  *runes_model;
extern  cvar_t  *runes_max;
extern  cvar_t  *team_lockskin;
extern  cvar_t  *match_latejoin;
extern  cvar_t  *hook_maxdamage;
extern  char    vote_value[64];
extern  cvar_t  *qualifier_skinname;
extern  cvar_t  *armor_body;
extern  cvar_t  *match_startsound;
extern  cvar_t  *match_endmusic;
extern  cvar_t  *pack_bullets;
extern  cvar_t  *start_slugs;
extern  cvar_t  *hook_holdtime;
extern  cvar_t  *vote_enable_frag;
extern  cvar_t  *vote_enable_kick;
extern  char    match_motd[1024];
extern  char    match_info[1024];
extern  char    voted_botname[32];
extern  int     overtime_timer;
extern  int     frag_offset;
#define MAX_BANS    200
extern  char    pl_bname[MAX_BANS][16];
extern  char    pl_names[MAX_BANS][16];
extern  char    pl_pass[MAX_BANS][32];
extern  char    pl_addr[MAX_BANS][MAX_ADDRESS];
extern  int     next_map;

// osp_hiscore.c (<INVENTED FILENAME>). One entry of the per-map high
// score table.  Type and member names <INVENTED>.
// The three fields are drawn in fixed-width scoreboard columns, so they are
// short.  OSP_HS_FIELD is what the file parser and the date formatter write
// through, and it has to match.
#define OSP_HS_FIELD    16

typedef struct {
    char    name[OSP_HS_FIELD];
    char    score[OSP_HS_FIELD];
    char    date[OSP_HS_FIELD];
    int     isnew;          // 1 = set during this map, drawn with a '*'
} hs_player_t;

extern  int         hs_mode;        // 1 = fraglimit/FPH, 2 = timelimit/frags
extern  int         hs_limit;
extern  hs_player_t p_table[10];
extern  char        hs_table[1400];
extern  cvar_t      *client_highscores;
extern  int         sync_frame;
extern  int         endlvl_frame;
extern  int         manual_map;

// osp_cmds.c (<INVENTED FILENAME>). The client/vote/referee commands.
// FL_OSP_NOCMD is edict_t.flags bit 0x2000, the mod's own.  <invented name>.
#define FL_OSP_NOCMD    0x2000
// edict_t.flags bit 0x10000 -- the mod's "this client is a bot" flag.
#define FL_OSP_BOT      0x10000

// What the status bar shows as text: the first of the general configstrings.  v2.75 had
// their numbers, 0x620 to 0x62a.  With g_protocol_extensions 1 those are for models.
#define CS_OSP_ID           (game.csr.general + 0)              // whom one is looking at
#define CS_OSP_CLOCK        (game.csr.general + 1)
#define CS_OSP_BEHIND       (game.csr.general + 2)
#define CS_OSP_STATUS_DM    (game.csr.general + 3)              // frags, or "WARMUP"
#define CS_OSP_RANK         (game.csr.general + 4)
#define CS_OSP_TEAM(t)      (game.csr.general + 5 + (t) * 2)    // the name of a team
#define CS_OSP_SCORE(t)     (game.csr.general + 6 + (t) * 2)
#define CS_OSP_VERSION      (game.csr.general + 9)
#define CS_OSP_ENDINFO      (game.csr.general + 10)

// item_settings bits, read off the vote handlers' and/or masks.
#define ITEM_SET_QUAD   1
#define ITEM_SET_BFG    8

void     OSP_motd_cmd(edict_t *ent);
void     OSP_talkto_cmd(edict_t *ent);
void     OSP_ready_cmd(edict_t *ent, int quiet);
void     OSP_highscores_cmd(edict_t *ent);
void     OSP_showinfo_cmd(edict_t *ent);
void     OSP_accuracy_cmd(edict_t *ent);
void     OSP_accuracyInfo(edict_t *ent, char *name, int cid);
void     OSP_oldaccuracy_cmd(edict_t *ent);
void     OSP_oldAccuracyInfo(edict_t *ent, int cid);
bool     OSP_refuseReferee(edict_t *ent);
bool     OSP_isLatecomer(edict_t *ent);
bool     OSP_refuseLatecomer(edict_t *ent);
void     OSP_ffajoin_cmd(edict_t *ent);
void     OSP_vote_cmd(edict_t *ent, int a, int b, char *what, char *value);
void     OSP_map_vote(void);
void     OSP_config_vote(void);
void     OSP_timelimit_vote(void);
void     OSP_fraglimit_vote(void);
void     OSP_hook_vote(void);
void     OSP_runes_vote(void);
void     OSP_toggle_vote(void);
void     OSP_bfg_vote(void);
void     OSP_quad_vote(void);
void     OSP_throwOut(edict_t *ent);
bool     OSP_isOut(edict_t *ent);
void     OSP_dropThrownOut(void);
bool     OSP_isLoading(edict_t *ent);
void     OSP_countLoading(void);
void     OSP_turnAway(edict_t *ent);
void     OSP_kick_vote(void);
void     OSP_specbot_vote(void);
void     OSP_addbots_vote(void);
void     OSP_removebots_vote(void);
void     OSP_checkVote(void);
void     OSP_clearVotes(void);
void     OSP_voteinfo(edict_t *ent, bool broadcast);
void     OSP_listItems(char *out);
void     OSP_playertime_cmd(edict_t *ent);
void     OSP_oldscores_cmd(edict_t *ent);
void     OSP_muzzle_cmd(edict_t *ent);
bool     OSP_takesReferees(void);
void     OSP_isreferee_cmd(edict_t *ent);
void     OSP_referee_cmd(edict_t *ent);
void     OSP_rhelp_cmd(edict_t *ent);
void     OSP_rkick_cmd(edict_t *ent);
void     OSP_rmap_cmd(edict_t *ent);
void     OSP_rtimelimit_cmd(edict_t *ent);
void     OSP_rfraglimit_cmd(edict_t *ent);
void     OSP_rbanlist_cmd(edict_t *ent);
void     OSP_rban_cmd(edict_t *ent, char *who);
void     OSP_rbanaddr_cmd(edict_t *ent);
void     OSP_runban_cmd(edict_t *ent);
void     OSP_runbanaddr_cmd(edict_t *ent);
void     OSP_hookon_cmd(edict_t *ent);
void     OSP_hookoff_cmd(edict_t *ent);

// osp_main.c (<INVENTED FILENAME>).
void        OSP_configLoad(void);
void     OSP_configList(edict_t *ent);
bool OSP_configExists(edict_t *ent, char *name);
bool OSP_configFileExists(char *name);
int      OSP_matchMode(void);
void     OSP_gameInit(void);
void     OSP_levelReset(void);
void     OSP_endClean(void);
void     OSP_configChanged(void);
void     OSP_initWeapItem(void);
void     OSP_listDisabledItems(char *buf);
void     OSP_clientConfigString(edict_t *ent, short index, const char *string);
void     OSP_clearStats(edict_t *ent);
void     OSP_restartStats(edict_t *ent);
void     OSP_setStats(edict_t *ent);
void     OSP_showFrags(edict_t *ent);
void     OSP_updateClock(void);
void     OSP_getDateInfo(char *out);
void     OSP_checkAnnounce(edict_t *ent);
bool PlayerIdCanSee(edict_t *a, edict_t *b);
int      OSP_setID(edict_t *ent);
bool OSP_changeID(edict_t *ent);
int      OSP_initID(void);
bool loc_CanSee(edict_t *targ, edict_t *inflictor);
void     loc_buildboxpoints(vec3_t p[8], vec3_t org, vec3_t mins, vec3_t maxs);
int      OSP_checkItems(void);
void     OSP_changeItems(void);
void     OSP_removeItem(char *classname);
void     OSP_spawnItem(char *classname);
void     OSP_checkSync(void);
int      OSP_countReady(void);
void     OSP_setAllAccuracy(void);
void     OSP_setSingleAccuracy(edict_t *ent);
void     OSP_startDemos(void);
void     OSP_warmupItems(edict_t *ent);
void     OSP_closeMenus(void);
void     OSP_serverbotsRemove(void);
void     OSP_saveClient(edict_t *ent);
void     OSP_forgetClient(edict_t *ent);
void     OSP_recoverClient(edict_t *ent, char *userinfo);
void     OSP_giveClientID(edict_t *ent);
void     OSP_clearClients(void);
int      OSP_serverPort(void);
void     OSP_consoleStamp(void);
edict_t *OSP_findPlayer(const char *name);
char    *OSP_args(void);
void     OSP_setFeatures(void);
void     OSP_setupAdminLog(void);
void     OSP_playerAnnounce(edict_t *ent, char sound);
void     OSP_parseArmor(void);
void     OSP_parseString(const char *s, gitem_armor_t *info);
void     OSP_setMOTD(void);
void     OSP_showMOTD(void);
void     OSP_setShowParams(void);
void     OSP_showParams(void);
void     OSP_showScores(int *list, int count, edict_t *ent);
void     OSP_showPlayer(edict_t *ent);

// osp_teams.c / osp_players.c (<INVENTED FILENAMES>).
int      OSP_teamCount(int team);
int      OSP_teamReady(int team);
bool     OSP_isLockedOut(edict_t *ent, int team);
bool     OSP_mayJoin(edict_t *ent, int team);
void     OSP_dropInvitation(edict_t *ent);
bool OSP_1v1Team(edict_t *ent);
void     OSP_1v1Add(edict_t *ent);
void     OSP_1v1QueueCheck(void);
void     OSP_initTeamFrags(edict_t *ent);
void     OSP_playerTeamFrags(edict_t *ent);
void     OSP_updateTeamFrags(void);
void     OSP_defaultteam_cmd(edict_t *ent);
void     OSP_defaultjoincode_cmd(edict_t *ent);
void     OSP_joincode_cmd(edict_t *ent);
void     OSP_teamname_cmd(edict_t *ent);
void     OSP_teamskin_cmd(edict_t *ent);
void     OSP_teamjoin_cmd(edict_t *ent, char *teamname);
void     OSP_switchteam_cmd(edict_t *ent);
void     OSP_teaminvite_cmd(edict_t *ent);
void     OSP_lockteam_cmd(edict_t *ent);
void     OSP_unlockteam_cmd(edict_t *ent);
void     OSP_readyteam_cmd(edict_t *ent);
void     OSP_notreadyteam_cmd(edict_t *ent);
void     OSP_captain_cmd(edict_t *ent);
void     OSP_captains_cmd(edict_t *ent);
void     OSP_kickplayer_cmd(edict_t *ent);
void     OSP_1v1queue_cmd(edict_t *ent);
void     OSP_teamReset(void);
void     OSP_findTeamWinner(void);
bool OSP_overtimeWork(int count);
void     OSP_showTeamScores(edict_t *ent);
void     OSP_showBIGTeamScores(edict_t *ent);
void     OSP_show1v1Scores(edict_t *ent);
void     OSP_sayteam_cmd(edict_t *ent, const char *msg);

void     EnitityListClean(void);    // sic -- the target's own typo, in p_camera.c
edict_t *NextMap(void);

void     OSP_initHighScores(void);
void     OSP_formatHighScores(void);
void     OSP_showHighScores(void);
void     OSP_updateHighScores(void);
void     OSP_loadHighScores(void);
void     OSP_writeHighScores(void);
bool OSP_makeHSDir(char *base);
int      OSP_readLine(FILE *f, char *a, char *b, char *c);
void     OSP_highscoreDate(char *out);

// client data that stays across deathmatch respawns
typedef struct {
    client_persistant_t coop_respawn;
    int         enterframe;         // level.framenum the client entered the game
    int         score;              // frags, etc

    vec3_t      cmd_angles;         // angles sent over in the last command

    // Moved here out of client_persistant_t; see the note there.
    int         game_helpchanged;
    int         helpchanged;

    bool    spectator;          // client is a spectator

    // OSP: 736 bytes of the mod's own per-match state, at the end of the struct.
    // `osp_rNNN` is the field's byte offset inside this block and nothing more;
    // a field gets a real name only when something actually names it.
    int       osp_r000;
    int       clientid;
    int       osp_r00c;
    int       osp_r010;
    int       osp_r014;
    int       osp_r018;
    int       osp_r01c;
    int       entered;      // the player state: 1, 2, 4, 8, 0x10
    int       osp_r024;
    int       osp_r028;
    int       osp_r02c;
    int       osp_r030;
    int       osp_r034;
    char      osp_r038[64]; // the last player-ID string sent
    int       osp_r078;
    byte      osp_r07c[1];
    // `char`, and a joincode string.
    char      osp_r07d[19];
    // OSP_showFrags and OSP_setStats cache what they last pushed into the
    // status bar here, so an unchanged cell costs no network traffic.
    int       osp_r090;
    int       osp_r094;
    int       osp_r098;
    int       osp_r09c;
    int       osp_r0a0;     // countdown, decremented by CameraCmd
    byte      osp_r0a4[4];
    int       osp_r0a8;
    int       osp_r0ac;
    int       osp_r0b0;
    int       osp_r0d4;
    int       osp_r0d8;
    int       osp_r0dc;
    int       osp_r0e0;
    int       osp_r0e4;
    int       osp_r0e8;
    int       osp_r0ec;
    int       osp_r0f0;
    char      osp_r0f4[256];   // the skin name in force for this client
    // Invented names: ClientThink's 16-sample ping accumulator.
    int       osp_r1f4;     // sample count
    unsigned  osp_r1f8;     // sample sum
    int       osp_r1fc;     // next sample frame
    int       osp_r200;
    int       osp_r204;
    int       osp_r208;
    int       osp_r20c;
    int       osp_r210;
    // `char`: a saved netname.
    char      osp_r214[32];
    int       osp_r234;
    int       osp_r238;
    int       osp_r23c;
    int       osp_r240;
    int       osp_r244;
    int       osp_r248;
    unsigned  osp_r24c;
    int       osp_r250;
    int       osp_r254;
    int       osp_r258;
    int       osp_r25c;
    int       osp_r260;
    int       osp_r264;
    int       osp_r268;
    byte      osp_r26c[36];
    int       osp_r290;
    int       osp_r294;
    int       osp_r298;
    int       osp_r29c;
    int       osp_r2a0;
    int       osp_r2a4;
    int       osp_r2a8;
    int       osp_r2ac;
    int       osp_r2b0;
    int       osp_r2b4;
    int       osp_r2b8;
    int       osp_r2bc;
    int       osp_r2c0;
    int       osp_r2c4;
    int       team;         // the team index
    int       osp_r2cc;
    int       osp_r2d0;
    int       osp_r2d4;
    int       osp_r2d8;
    int       osp_r2dc;

    int       osp_left_framenum;    // when they last left the game to watch
    bool      osp_removed;          // `kickplayer` took them off team osp_r2cc
    bool      osp_invited;          // osp_r030 and osp_r2cc are the invitation's, and
    int       osp_before_r030;      // these are what they were, see OSP_dropInvitation
    int       osp_before_r2cc;
    bool      osp_asked;            // whether they are a referee, and has yet to answer
    int       osp_command_due;      // in osp_frames, see OSP_tooManyCommands
    int       osp_answer_framenum;  // too late, unless they say by then that
                                    // they are a referee
    int       osp_out_frames;       // until a bot may have the place of a client that
                                    // was thrown out
    int       osp_load_frames;      // how long they have been loading, see OSP_isLoading
} client_respawn_t;

// this structure is cleared on each PutClientInServer(),
// except for 'client->pers'
struct gclient_s {
    // known to server
    player_state_t  ps;             // communicated by server to clients
    int             ping;

    // private to game
    client_persistant_t pers;
    client_respawn_t    resp;
    pmove_state_t       old_pmove;  // for detecting out-of-pmove changes

    bool    showscores;         // set layout stat
    bool    showinventory;      // set layout stat
    bool    showhelp;
    bool    showhelpicon;

    int         ammo_index;

    int         buttons;
    int         oldbuttons;
    int         latched_buttons;

    bool    weapon_thunk;

    const gitem_t   *newweapon;

    // sum up damage over an entire frame, so
    // shotgun blasts give a single big kick
    int         damage_armor;       // damage absorbed by armor
    int         damage_parmor;      // damage absorbed by power armor
    int         damage_blood;       // damage taken out of health
    int         damage_knockback;   // impact damage
    vec3_t      damage_from;        // origin for vector calculation

    float       killer_yaw;         // when dead, look at killer

    weaponstate_t   weaponstate;
    vec3_t      kick_angles;    // weapon kicks
    vec3_t      kick_origin;
    float       v_dmg_roll, v_dmg_pitch, v_dmg_time;    // damage kicks
    float       fall_time, fall_value;      // for view drop on fall
    float       damage_alpha;
    float       bonus_alpha;
    vec3_t      damage_blend;
    vec3_t      v_angle;            // aiming direction
    float       bobtime;            // so off-ground doesn't change it
    vec3_t      oldviewangles;
    vec3_t      oldvelocity;

    int       next_drown_framenum;
    int         old_waterlevel;
    int         breather_sound;

    int         machinegun_shots;   // for weapon raising

    // animation vars
    int         anim_end;
    int         anim_priority;
    bool    anim_duck;
    bool    anim_run;

    // powerup timers
    int         quad_framenum;
    int         invincible_framenum;
    int         breather_framenum;
    int         enviro_framenum;

    bool    grenade_blew_up;
    int       grenade_framenum;
    int         silencer_shots;
    int         weapon_sound;

    int         pickup_msg_framenum;
    int         respawn_framenum;       // can respawn when time > this
    pmenuhnd_t  *menu;              // id CTF's own field
    bool        inmenu;
    // p_menu.c departure 3: a menu redraw the input earned, flushed at the
    // engine's cadence in ClientEndServerFrame rather than at the rate the
    // player can hold down a cursor key.
    int         menutime;           // next allowed refresh, in osp_frames
    bool        menudirty;

#define FLOOD_MSGS  10

    float       flood_locktill;             // locked from talking
    float       flood_when[FLOOD_MSGS];     // when messages were said
    int         flood_whenhead;             // head pointer for when said

    // OSP: 136 bytes of new gclient_t state, at the end.  Same convention as the
    // client_respawn_t block above -- `osp_tNNN` is the byte offset inside this
    // block and is not a recovered name.  The three grapple members are id CTF's,
    // with the CTF prefix stripped.
    edict_t   *grapple;
    int       grapplestate;
    float     grapplereleasetime;
    float     osp_t00c;
    edict_t   *chase_target;
    bool  update_chase;
    int       osp_t018;
    byte      osp_t01c[4];
    float     osp_t020;
    int       osp_t024;
    short     osp_t028[2];  // the previous ucmd->angles pair
    byte      osp_t02c[8];
    byte      osp_t034[4];
    int       osp_t038;
    edict_t   *osp_t03c;    // camera target
    int       osp_t040;
    int       osp_t044;
    vec3_t    osp_t048;     // camera target death position
    double    osp_t054;     // camera XY lag
    double    osp_t05c;     // camera Z lag
    double    osp_t064;     // camera angle lag
    float     osp_t06c;
    float     osp_t070;
    float     osp_t074;
    float     osp_t078;
    float     osp_t07c;
    float     osp_t080;
    float     osp_t084;
};

extern  gclient_t   saved_clients[MAX_CLIENTS];

struct edict_s {
    entity_state_t  s;
    struct gclient_s    *client;    // NULL if not a player
                                    // the server expects the first part
                                    // of gclient_s to be a player_state_t
                                    // but the rest of it is opaque

    qboolean    inuse;
    int         linkcount;

    // FIXME: move these fields to a server private sv_entity_t
    list_t      area;               // linked to a division node or leaf

    int         num_clusters;       // if -1, use headnode instead
    int         clusternums[MAX_ENT_CLUSTERS];
    int         headnode;           // unused if num_clusters != -1
    int         areanum, areanum2;

    //================================

    int         svflags;
    vec3_t      mins, maxs;
    vec3_t      absmin, absmax, size;
    solid_t     solid;
    int         clipmask;
    edict_t     *owner;

    //================================

    entity_state_extension_t    x;

    // DO NOT MODIFY ANYTHING ABOVE THIS, THE SERVER
    // EXPECTS THE FIELDS IN THAT ORDER!

    //================================
    int         movetype;
    int         flags;

    char        *model;
    float       freetime;           // sv.time when the object was freed

    //
    // only used locally in game, not by server
    //
    char        *message;
    char        *classname;
    int         spawnflags;

    int       timestamp;

    float       angle;          // set in qe3, -1 = up, -2 = down
    char        *target;
    char        *targetname;
    char        *killtarget;
    char        *team;
    char        *pathtarget;
    char        *deathtarget;
    char        *combattarget;
    edict_t     *target_ent;

    float       speed, accel, decel;
    vec3_t      movedir;
    vec3_t      pos1, pos2;

    vec3_t      velocity;
    vec3_t      avelocity;
    int         mass;
    int       air_finished_framenum;
    float       gravity;        // per entity gravity multiplier (1.0 is normal)
                                // use for lowgrav artifact, flares

    edict_t     *goalentity;
    edict_t     *movetarget;
    float       yaw_speed;
    float       ideal_yaw;

    int         nextthink;
    void        (*prethink)(edict_t *ent);
    void        (*think)(edict_t *self);
    void        (*blocked)(edict_t *self, edict_t *other);         // move to moveinfo?
    void        (*touch)(edict_t *self, edict_t *other, cplane_t *plane, csurface_t *surf);
    void        (*use)(edict_t *self, edict_t *other, edict_t *activator);
    void        (*pain)(edict_t *self, edict_t *other, float kick, int damage);
    void        (*die)(edict_t *self, edict_t *inflictor, edict_t *attacker, int damage, vec3_t point);

    int       touch_debounce_framenum;        // are all these legit?  do we need more/less of them?
    int       pain_debounce_framenum;
    int       damage_debounce_framenum;
    int       fly_sound_debounce_framenum;    // move to clientinfo
    int       last_move_framenum;

    int         health;
    int         max_health;
    int         gib_health;
    int         deadflag;
    int       show_hostile;

    int       powerarmor_framenum;

    char        *map;           // target_changelevel

    int         viewheight;     // height above origin where eyesight is determined
    int         takedamage;
    int         dmg;
    int         radius_dmg;
    float       dmg_radius;
    int         sounds;         // make this a spawntemp var?
    int         count;

    edict_t     *chain;
    edict_t     *enemy;
    edict_t     *oldenemy;
    edict_t     *activator;
    edict_t     *groundentity;
    int         groundentity_linkcount;
    edict_t     *teamchain;
    edict_t     *teammaster;

    edict_t     *mynoise;       // can go in client only
    edict_t     *mynoise2;

    int         noise_index;
    int         noise_index2;
    float       volume;
    float       attenuation;

    // timing variables
    float       wait;
    float       delay;          // before firing targets
    float       random;

    int       last_sound_framenum;

    int         watertype;
    int         waterlevel;

    vec3_t      move_origin;
    vec3_t      move_angles;

    // move this to clientinfo?
    int         light_level;

    int         style;          // also used as areaportal number

    const gitem_t   *item;      // for bonus items

    // common data blocks
    moveinfo_t      moveinfo;
    monsterinfo_t   monsterinfo;

    char            osp_e37c[MAX_ADDRESS];  // the client's address, without the port
    int             osp_e39c;
    // ClientUserinfoChanged's client_infochange lockout.  v2.75 kept it in
    // the Gladiator SDK's `char *charname` and cast the frame number to and
    // from a pointer, which does not round-trip on a 64-bit build.
    int             osp_infochange_framenum;
    char            osp_e3a0[16];   // default team name
    char            osp_e3b0[80];   // default team skin
    int             osp_e400;
    int             osp_e404;
    int             osp_e408;
    byte            osp_e40c[20];
    int             osp_e420;

    char            *name;
    char            *skin;
    char            *charfile;
    char            *charname;

    visiblebbox_t   box;
};

#include "osp_stats.h"
