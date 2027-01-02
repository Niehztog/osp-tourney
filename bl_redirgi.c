//===========================================================================
//
// Name:                bl_redirgi.c
// Function:        redirect the game import structure
// Programmer:      Mr Elusive (MrElusive@demigod.demon.nl)
// Last update: 1999-02-10
// Tab Size:        3
//===========================================================================

#include "g_local.h"

#ifdef BOT

#include "bl_main.h"
#include "bl_redirgi.h"

#define MAX_COMMANDARGUMENTS            20
#define MAX_NETWORKMESSAGE              2048
#define MAX_MUZZLEFLASHES               32

//network message
typedef struct bot_networkmessage_s
{
    int writebyte;                                          //current byte to write in message
    int readbyte;                                           //current byte to read from the message
    qboolean overflowed;                                    //a write did not fit
    unsigned char message[MAX_NETWORKMESSAGE];  //message data
} bot_networkmessage_t;
//muzzle flash information
typedef struct bot_muzzleflashinfo_s
{
    int muzzleflash;        //muzzle flash number
    char *sound;            //name of the sound
    float radius;           //light radius
    float r, g, b;          //rgb light color
    float time;             //light alive time
    float decay;            //light decay
} bot_muzzleflashinfo_t;

//the gi will be redirected through botimport
game_import_t newgameimport;
//command arguments for the bots
char *commandarguments[MAX_COMMANDARGUMENTS];
char commandline[MAX_STRING_CHARS];
//last created cvar
cvar_t *lastcreatedcvar;
//the model and sound indexes
char *modelindexes[MAX_MODELINDEXES];
char *soundindexes[MAX_SOUNDINDEXES];
char *imageindexes[MAX_SOUNDINDEXES];
//global network message
bot_networkmessage_t networkmessage;
//soundindex of sound played with muzzleflash
int muzzleflashsoundindex[MAX_MUZZLEFLASHES];
//somebody whose place the server has just given away, see ClientConnect
edict_t *replacedclient;
//
#define NUMVERTEXNORMALS    162

float   avertexnormals[NUMVERTEXNORMALS][3] =
{
#include "anorms.h"
};

/*

g_weapons.c
-----------

//Grenade_Touch
//GRENade Launcher Bounce 1b
gi.sound (ent, CHAN_VOICE, gi.soundindex ("weapons/grenlb1b.wav"), 1, ATTN_NORM, 0);
//bfg_touch
//BFG eXplosion 1b (bfg ball hit)
gi.sound (self, CHAN_VOICE, gi.soundindex ("weapons/bfg__x1b.wav"), 1, ATTN_NORM, 0);
//fire_bfg
//BFG Launch 1a (bfg ball movement)
bfg->s.sound = gi.soundindex ("weapons/bfg__l1a.wav");
//fire_rocket
//"weapons/rockfly.wav"     //ROCKet FLY sound
rocket->s.sound = gi.soundindex ("weapons/rockfly.wav");

"weapons/grenlx1a.wav"      //GRENade Launcher eXplosion 1a
"weapons/rocklx1a.wav"      //ROCKet Launcher eXplosion 1a


entity_state_t->sound
---------------------

"weapons/chngnu1a.wav",     //CHaiNGuN start Up 1a (zoom up)
"weapons/chngnl1a.wav",     //CHaiNGuN Launch 1a (zoom)
"weapons/chngnd1a.wav",     //CHaiNGuN shut Down 1a (zoom down)

"weapons/hyprbl1a.wav",     //HYPeRBlaster Lauch (constant zooming)
"weapons/hyprbd1a.wav",     //HYPeRBlaster shut Down of weapon
"weapons/hyprbu1a.wav",     //HYPeRBlaster start Up of weapon (unused?)

"weapons/bfg_hum.wav",      //BFG humming sound
*/

//muzzle flash information
bot_muzzleflashinfo_t muzzleflashinfo[MAX_MUZZLEFLASHES] =
{
//Blaster
    {MZ_BLASTER,        "weapons/blastf1a.wav"},    //BLASTer Fire
//Shotgun
    {MZ_SHOTGUN,        "weapons/shotgf1b.wav"},    //SHOTGun Fire 1b
                            //"weapons/shotgr1b.wav     //SHOTGun Reload 1b
//Super Shotgun
    {MZ_SSHOTGUN,       "weapons/sshotf1b.wav"},    //Super SHOTgun Fire 1b
                            //"weapons/sshotr1b.wav",   //Super SHOTgun Reload 1b
//Machinegun
    {MZ_MACHINEGUN, "weapons/machgf1b.wav"},    //MACHineGun Fire 1b (tock)
                            //"weapons/machgf2b",       //same tock, different sound frequency
                            //"weapons/machgf3b",       //etc.
                            //"weapons/machgf4b",
                            //"weapons/machgf5b"
//Chaingun
    {MZ_CHAINGUN1,      "weapons/machgf1b.wav"},    //firing one bullet (machine gun sound)
    {MZ_CHAINGUN2,      "weapons/machgf1b.wav"},    //firing two bullets (machine gun sound)
    {MZ_CHAINGUN3,      "weapons/machgf1b.wav"},    //firing three bulltes (machine gun sound)
//Grenade Launcher
    {MZ_GRENADE,        "weapons/grenlf1a.wav"},    //GRENade Launcher Fire 1a
                            //"weapons/grenlr1a.wav",   //GRENade Launcher Reload 1a
//Rocket launcher
    {MZ_ROCKET,         "weapons/rocklf1a.wav"},    //ROCKet Launcher Fire 1a
                            //"weapons/rocklr1a.wav",   //ROCKet Launcher Reload 1a
//Hyperblaster
    {MZ_HYPERBLASTER,   "weapons/hyprbf1a.wav"},    //HYPeRBlaster Fire 1a
//Railgun
    {MZ_RAILGUN,        "weapons/railgf1a.wav"},    //RAILGun Fire 1a
                            //"weapons/railgr1a.wav",   //RAILGun Reload 1a (unused ?)
//BFG
    {MZ_BFG,                "weapons/bfg__f1y.wav"},    //BFG Fire 1y
    //
    {MZ_LOGIN,          NULL},
    {MZ_LOGOUT,         NULL},
    {MZ_RESPAWN,        "misc/spawn1.wav"},
    {MZ_ITEMRESPAWN,    "items/respawn1.wav"},
    //{MZ_BOOMERGUN,        NULL}, //only in < v3.20
#ifdef XATRIX
    //RAFAEL
    {MZ_IONRIPPER,      NULL},
    {MZ_BLUEHYPERBLASTER,       NULL},
    {MZ_PHALANX,        NULL},
    {MZ_SILENCED,       NULL},  // bit flag ORed with one of the above numbers
    //END RAFAEL
#endif //XATRIX
#ifdef ROGUE
    //ROGUE
    {MZ_ETF_RIFLE,      NULL},
    {MZ_UNUSED,         NULL},
    {MZ_SHOTGUN2,       NULL},
    {MZ_HEATBEAM,       NULL},
    {MZ_BLASTER2,       NULL},
    {MZ_TRACKER,        NULL},
    {MZ_NUKE1,          NULL},
    {MZ_NUKE2,          NULL},
    {MZ_NUKE4,          NULL},
    {MZ_NUKE8,          NULL},
    //END ROGUE
#endif //ROGUE
    {-1, NULL}
};

//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005070..100050C5
// gamei386.so: 00079BC4..00079C24
void ClearIndexes(void)
{
    //NOTE: at level changes the individual strings are already freed
    //      with gi.FreeTags(TAG_LEVEL), so there's no need to free them
    //      here, we'll just clear the pointer arrays (indexes)
    memset(modelindexes, 0, MAX_MODELINDEXES * sizeof(char *));
    memset(soundindexes, 0, MAX_SOUNDINDEXES * sizeof(char *));
    memset(imageindexes, 0, MAX_IMAGEINDEXES * sizeof(char *));
    memset(muzzleflashsoundindex, 0, MAX_MUZZLEFLASHES * sizeof(int)); //Riv++
} //end of the function ClearIndexes
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100050C5..10005180
// gamei386.so: 00079C24..00079CB8
void BotInitMuzzleFlashToSoundindex(void)
{
    int i, j, mf;

    for (i = 0; muzzleflashinfo[i].muzzleflash >= 0; i++)
    {
        mf = muzzleflashinfo[i].muzzleflash;
        //if the muzzle flash is valid
        if (mf >= 0 && mf < MAX_MUZZLEFLASHES)
        {
            //if the muzzle flash uses sounds
            if (muzzleflashinfo[i].sound)
            {
                for (j = 0; j < MAX_SOUNDINDEXES; j++)
                {
                    if (soundindexes[j])
                    {
                        if (!Q_stricmp(soundindexes[j], muzzleflashinfo[i].sound))
                        {
                            muzzleflashsoundindex[mf] = j;
//                          gi.dprintf("mf %d: sound %s, index %d\n", mf, soundindexes[j], j);
                            break;
                        } //end if
                    } //end if
                } //end for
            } //end if
        } //end if
    } //end for
} //end of the function BotInitMuzzleFlashToSoundindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005180..100051C2
// gamei386.so: 00079CB8..00079CFB
void BotDumpModelindex(void)
{
    int i;
    for (i = 0; i < MAX_MODELINDEXES; i++)
    {
        gi.dprintf("%3d: %s\n", i, modelindexes[i]);
    } //end for
} //end of the function BotDumpModelindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100051C2..10005204
// gamei386.so: 00079CFC..00079D3F
void BotDumpSoundindex(void)
{
    int i;
    for (i = 0; i < MAX_SOUNDINDEXES; i++)
    {
        gi.dprintf("%3d: %s\n", i, soundindexes[i]);
    } //end for
} //end of the function BotDumpSoundindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005204..10005246
// gamei386.so: 00079D40..00079D83
void BotDumpImageindex(void)
{
    int i;
    for (i = 0; i < MAX_IMAGEINDEXES; i++)
    {
        gi.dprintf("%3d: %s\n", i, imageindexes[i]);
    } //end for
} //end of the function BotDumpImageindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005246..10005276
// gamei386.so: 00079D84..00079DB0
void BotClearCommandArguments(void)
{
    int i;
    for (i = 0; i < MAX_COMMANDARGUMENTS; i++)
    {
        commandarguments[i] = NULL;
    } //end for
} //end of the function BotClearCommandArguments
//===========================================================================
// stores a command and its arguments, the last of which is NULL
//
// The line they make together went into 150 characters, whatever its length.  A bot that
// said a little more overwrote what comes after them, and so did a long line of a bot file.
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     commandarguments, commandline
//===========================================================================
static void BotStoreArguments(char *str, va_list ap)
{
    int i;

    BotClearCommandArguments();
    commandarguments[0] = str;
    for (i = 1; i < MAX_COMMANDARGUMENTS; i++)
    {
        commandarguments[i] = va_arg(ap, char *);
        if (!commandarguments[i]) break;
    } //end for
    if (i >= MAX_COMMANDARGUMENTS)
    {
        newgameimport.error("BotClientCommand: too many arguments");
    } //end if
    commandline[0] = '\0';
    for (i = 1; i < MAX_COMMANDARGUMENTS; i++)
    {
        if (!commandarguments[i]) break;
        if (i > 1) Q_strlcat(commandline, " ", sizeof(commandline));
        Q_strlcat(commandline, commandarguments[i], sizeof(commandline));
    } //end for
} //end of the function BotStoreArguments
//===========================================================================
// terminate the arguments with a NULL string
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
void ClientCommand (edict_t *ent);

// gamex86.dll: 10005276..1000537A
// gamei386.so: 00079DB0..00079EB7
void BotClientCommand(int client, char *str, ...)
{
    edict_t *clent;
    va_list ap;

    va_start(ap, str);
    BotStoreArguments(str, ap);
    va_end(ap);
    clent = g_edicts + 1 + client;
    ClientCommand(clent);
    BotClearCommandArguments();
} //end of the function BotClientCommand
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
void ServerCommand(void);

// gamex86.dll: 1000537A..1000545E
// gamei386.so: 00079EB8..00079F9E
void BotServerCommand(char *str, ...)
{
    va_list ap;

    va_start(ap, str);
    BotStoreArguments(str, ap);
    va_end(ap);
    ServerCommand();
    BotClearCommandArguments();
} //end of the function BotServerCommand
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 1000545E..10005538
// gamei386.so: 00079FA0..0007A06A
void BotStoreClientCommand(char *str, ...)
{
    va_list ap;

    va_start(ap, str);
    BotStoreArguments(str, ap);
    va_end(ap);
} //end of the function BotStoreClientCommand
//===========================================================================
// returns the cvar with the given name
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
/*
// gamex86.dll: absent
// gamei386.so: absent
cvar_t *BotGet_cvar(char *var_name)
{
    cvar_t *cvar;

    if (!lastcreatedcvar)
    {
        //create a dummy cvar at the start of the Quake2 cvar list
        lastcreatedcvar = newgameimport.cvar("dummycvar", "0", CVAR_SERVERINFO);
    } //end if
    //go through the list of cvars
    for (cvar = lastcreatedcvar; cvar; cvar = cvar->next)
    {
        if (Q_strcasecmp(var_name, cvar->name) == 0)
        {
            return cvar;
        } //end if
    } //end for
    return NULL;
} //end of the function BotGet_cvar*/
//===========================================================================
// nobody is in this place, so there is no one to tell anything
//
// Whoever fired a shot may be gone when it kills, and v2.75 told them of the kill all the
// same.  Once a bot has been taken out the server has no client in its place, and Yamagi's
// ends with "SZ_GetSpace: overflow without allowoverflow set" then.
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
static bool NobodyThere(edict_t *ent)
{
    if (ent == replacedclient) return true;
    return ent->client && !ent->inuse && !ent->client->pers.connected;
} //end of the function NobodyThere
//===========================================================================
// what the engine is to print, and no more than it takes
//
// There was no limit.  A message repeats what somebody typed, and that alone can be as long
// as the buffer was.  Of one with 1024 characters or more Q2PRO prints nothing, Yamagi's
// server the beginning, and id's own writes past its buffer.
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
static void BotFormat(char *str, size_t size, const char *fmt, va_list ap)
{
    //what is cut off had the end of the line
    if (Q_vsnprintf(str, size, fmt, ap) >= size) str[size - 2] = '\n';
} //end of the function BotFormat
#if !USE_NEW_GAME_API
//===========================================================================
// prints for clients, no faster than they get through
//
// Id's server and Yamagi's keep what has to arrive for sure in 1384 bytes for each client,
// until the client has confirmed what was sent before.  Whoever is to get more than that is
// dropped as "overflowed": that was the answer to `r_banlist` with sixty names in the list,
// or to `vote map` with as many maps.  So what does not fit waits here.  Q2PRO does that
// itself.
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
#define PRINT_BURST         600     //bytes that can go out at once
#define PRINT_RATE          150     //bytes a frame after that
#define PRINT_WAITING       16384   //bytes that wait for one client at most

typedef struct bot_print_s
{
    struct bot_print_s *next;
    int level;
    int size;                       //of the message that the server makes of it
    char text[1];
} bot_print_t;

static struct
{
    bot_print_t *first, *last;
    int waiting;                    //bytes in the list
    int sent;                       //bytes of late, goes down with every frame
} prints[MAX_CLIENTS];

static void PrintNow(edict_t *ent, int level, const char *str, int size)
{
    prints[DF_ENTCLIENT(ent)].sent += size;
    newgameimport.cprintf(ent, level, "%s", str);
} //end of the function PrintNow

static void PrintForClient(edict_t *ent, int level, const char *str)
{
    int client = DF_ENTCLIENT(ent), size = strlen(str) + 3;
    bot_print_t *print;

    if (client < 0 || client >= game.maxclients)
    {
        newgameimport.cprintf(ent, level, "%s", str); //which is an error, and the engine says so
        return;
    } //end if
    if (!prints[client].first && prints[client].sent + size <= PRINT_BURST)
    {
        PrintNow(ent, level, str, size);
        return;
    } //end if
    if (prints[client].waiting + size > PRINT_WAITING) return;
    print = gi.TagMalloc(sizeof(bot_print_t) + size, TAG_GAME);
    print->next = NULL;
    print->level = level;
    print->size = size;
    strcpy(print->text, str);
    if (prints[client].last) prints[client].last->next = print;
    else prints[client].first = print;
    prints[client].last = print;
    prints[client].waiting += size;
} //end of the function PrintForClient

//something else that has to arrive for sure
static void PrintsMakeRoom(edict_t *ent, int size)
{
    int client = DF_ENTCLIENT(ent);

    if (client >= 0 && client < game.maxclients) prints[client].sent += size;
} //end of the function PrintsMakeRoom

//somebody else has their place now
void BotForgetPrints(edict_t *ent)
{
    int client = DF_ENTCLIENT(ent);
    bot_print_t *print;

    while ((print = prints[client].first))
    {
        prints[client].first = print->next;
        gi.TagFree(print);
    } //end while
    memset(&prints[client], 0, sizeof(prints[client]));
} //end of the function BotForgetPrints

//called with every frame
void BotSendPrints(void)
{
    int i;
    edict_t *ent;
    bot_print_t *print;

    for (i = 0; i < game.maxclients; i++)
    {
        ent = DF_CLIENTENT(i);
        prints[i].sent = max(prints[i].sent - PRINT_RATE, 0);
        if (prints[i].first && NobodyThere(ent)) BotForgetPrints(ent);
        while ((print = prints[i].first))
        {
            if (prints[i].sent && prints[i].sent + print->size > PRINT_BURST) break;
            PrintNow(ent, print->level, print->text, print->size);
            prints[i].first = print->next;
            if (!prints[i].first) prints[i].last = NULL;
            prints[i].waiting -= print->size;
            gi.TagFree(print);
        } //end while
    } //end for
} //end of the function BotSendPrints
#else
#define PrintForClient(ent, level, str) newgameimport.cprintf(ent, level, "%s", str)
#define PrintsMakeRoom(ent, size)       (void)0

void BotForgetPrints(edict_t *ent)
{
} //end of the function BotForgetPrints

void BotSendPrints(void)
{
} //end of the function BotSendPrints
#endif
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005538..100055DC
// gamei386.so: 0007A06C..0007A0EC
void Bot_cprintf(edict_t *ent, int printlevel, const char *fmt, ...)
{
    char str[MAX_STRING_CHARS];
    va_list ap;

    //if (!ent) return; //Riv++ ent == NULL means print to server console (dedicated or not)

    va_start(ap, fmt);
    BotFormat(str, sizeof(str), fmt, ap);
    va_end(ap);
    if (ent && ent->flags & FL_BOT) //Riv++
    {
        if (printlevel == PRINT_CHAT) BotLib_BotConsoleMessage(ent, CMS_CHAT, str);
        else BotLib_BotConsoleMessage(ent, CMS_NORMAL, str);
    } //end if
    else if (!ent)
    {
        newgameimport.cprintf(ent, printlevel, "%s", str);
    } //end else if
    else if (!NobodyThere(ent))
    {
        PrintForClient(ent, printlevel, str);
    } //end else if
} //end of the function Bot_cprintf
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100055DC..10005642
// gamei386.so: 0007A0EC..0007A142
void Bot_centerprintf(edict_t *ent, const char *fmt, ...)
{
    char str[MAX_STRING_CHARS];
    va_list ap;

    if (!(ent->flags & FL_BOT) && !NobodyThere(ent))
    {
        va_start(ap, fmt);
        BotFormat(str, sizeof(str), fmt, ap);
        va_end(ap);
        PrintsMakeRoom(ent, strlen(str) + 2);
        newgameimport.centerprintf(ent,  "%s", str);
    } //end if
} //end of the function Bot_centerprintf
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005642..10005728
// gamei386.so: 0007A144..0007A1F1
void Bot_bprintf(int printlevel, const char *fmt, ...)
{
    int j;
    char str[MAX_STRING_CHARS];
    edict_t *other;
    va_list ap;

    va_start(ap, fmt);
    BotFormat(str, sizeof(str), fmt, ap);
    va_end(ap);
    newgameimport.bprintf(printlevel, "%s", str);

    //print the message for all the bots
    for (j = 1; j <= game.maxclients; j++)
    {
        other = &g_edicts[j];
        if (!other->inuse) continue;
        if (!other->client) continue;
        if (!(other->flags & FL_BOT))
        {
            PrintsMakeRoom(other, strlen(str) + 3);
            continue;
        } //end if
        BotLib_BotConsoleMessage(other, CMS_NORMAL, str);
    } //end for
} //end of the function Bot_bprintf
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005728..1000576E
// gamei386.so: 0007A1F4..0007A240
void Bot_sound(edict_t *ent, int channel, int soundindex, float volume, float attenuation, float timeofs)
{
    BotLib_BotAddSound(ent, channel, soundindex, volume, attenuation, timeofs);
    newgameimport.sound(ent, channel, soundindex, volume, attenuation, timeofs);
} //end of the function Bot_sound
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 1000576E..1000580B
// gamei386.so: 0007A240..0007A2ED
int Bot_modelindex(const char *name)
{
    int i;

    i = newgameimport.modelindex(name);
    if (i < 0 || i >= MAX_MODELINDEXES)
        return i; //the bots know nothing of it
    //if the modelindex isn't set yet
    if (!modelindexes[i] && name)
    {
        modelindexes[i] = (char *) newgameimport.TagMalloc(strlen(name) + 1, TAG_LEVEL);
        strcpy(modelindexes[i], name);
        //if there's already a bot library loaded
        if (botglobals.firstbotlib)
        {
            //gi.dprintf("WARNING: bot library already loaded when precaching model %s\n", name);
            BotLib_BotLoadMap(NULL);
        } //end if
    } //end if
    return i;
} //end of the function Bot_modelindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 1000580B..100058A8
// gamei386.so: 0007A2F0..0007A39D
int Bot_soundindex(const char *name)
{
    int i;

    i = newgameimport.soundindex(name);
    if (i < 0 || i >= MAX_SOUNDINDEXES)
        return i; //the bots know nothing of it
    //if the soundindex isn't set yet
    if (!soundindexes[i] && name)
    {
        soundindexes[i] = (char *) newgameimport.TagMalloc(strlen(name) + 1, TAG_LEVEL);
        strcpy(soundindexes[i], name);
        //if there's already a bot library loaded
        if (botglobals.firstbotlib)
        {
            //gi.dprintf("WARNING: bot library already loaded when precaching sound %s\n", name);
            BotLib_BotLoadMap(NULL);
        } //end if
    } //end if
    return i;
} //end of the function Bot_soundindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100058A8..10005945
// gamei386.so: 0007A3A0..0007A44D
int Bot_imageindex(const char *name)
{
    int i;

    i = newgameimport.imageindex(name);
    if (i < 0 || i >= MAX_IMAGEINDEXES)
        return i; //the bots know nothing of it
    //if the imageindex isn't set yet
    if (!imageindexes[i] && name)
    {
        imageindexes[i] = (char *) newgameimport.TagMalloc(strlen(name) + 1, TAG_LEVEL);
        strcpy(imageindexes[i], name);
        //if there's already a bot library loaded
        if (botglobals.firstbotlib)
        {
            //gi.dprintf("WARNING: bot library already loaded when precaching image %s\n", name);
            BotLib_BotLoadMap(NULL);
        } //end if
    } //end if
    return i;
} //end of the function Bot_imageindex
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005945..100059D0
// gamei386.so: 0007A450..0007A4E4
void Bot_setmodel(edict_t *ent, const char *name)
{
    int i;

    newgameimport.setmodel(ent, name);
    i = ent->s.modelindex;
    if (i < 0 || i >= MAX_MODELINDEXES)
        return; //the bots know nothing of it
    //if the modelindex isn't set yet
    if (!modelindexes[i])
    {
        modelindexes[i] = (char *) newgameimport.TagMalloc(strlen(name) + 1, TAG_LEVEL);
        strcpy(modelindexes[i], name);
    } //end if
} //end of the function Bot_setmodel
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100059D0..10005A12
// gamei386.so: 0007A4E4..0007A508
int ReadShort(bot_networkmessage_t *m)
{
    int c;

    //reading past what was written is not meaningful; say so rather than
    //returning whatever the tail of the buffer happens to hold
    if (m->readbyte + 2 > m->writebyte)
    {
        m->readbyte = m->writebyte;
        return -1;
    } //end if
    c = (int) m->message[m->readbyte] + ((int) m->message[m->readbyte+1] << 8);
    m->readbyte += 2;
    return c;
} //end of the function ReadShort
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005A12..10005A3E
// gamei386.so: 0007A508..0007A51E
int ReadByte(bot_networkmessage_t *m)
{
    int c;

    if (m->readbyte + 1 > m->writebyte)
    {
        m->readbyte = m->writebyte;
        return -1;
    } //end if
    c = m->message[m->readbyte];
    m->readbyte++;
    return c;
} //end of the function ReadByte
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005A3E..10005A79
// gamei386.so: 0007A520..0007A55D
void BotWriteMessage(bot_networkmessage_t *m)
{
    int i;

    //a message that did not fit is incomplete, and half a message desyncs the
    //receiver's parser -- drop it rather than send it
    if (m->overflowed)
    {
        newgameimport.dprintf("WARNING: BotWriteMessage: message overflowed, dropped\n");
        return;
    } //end if
    for (i = 0; i < m->writebyte; i++)
    {
        newgameimport.WriteByte(m->message[i]);
    } //end for
    //gi.dprintf("network message written\n");
} //end of the function BotWriteMessage
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005A79..10005A92
// gamei386.so: 0007A560..0007A58E
void BotClearMessage(void)
{
    //clear the global network message
    networkmessage.writebyte = 0;
    networkmessage.readbyte = 0;
    networkmessage.overflowed = false;
} //end of the function BotClearMessage
//===========================================================================
//
// Parameter:               len, the number of bytes about to be written
// Returns:                 where to write them, or NULL if they do not fit
// Changes Globals:     networkmessage
//===========================================================================
static unsigned char *BotMessageSpace(int len)
{
    //the SDK's writers had no bound at all.  The buffer holds one whole
    //message and is only cleared when Bot_multicast or Bot_unicast flushes it,
    //so game code that writes bytes and then returns without multicasting
    //leaves writebyte where it was -- it accumulates across frames until
    //something overruns the 2048.  Report once per message and drop the rest.
    if (networkmessage.writebyte < 0 ||
        len > MAX_NETWORKMESSAGE - networkmessage.writebyte)
    {
        if (!networkmessage.overflowed)
        {
            newgameimport.dprintf("WARNING: bot network message overflow "
                                  "(%d bytes written, %d more wanted)\n",
                                  networkmessage.writebyte, len);
        } //end if
        networkmessage.overflowed = true;
        return NULL;
    } //end if
    return &networkmessage.message[networkmessage.writebyte];
} //end of the function BotMessageSpace
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005A92..10005B4D
// gamei386.so: 0007A590..0007A683
void Bot_multicast(const vec3_t origin, multicast_t to)
{
    int ent, muzzleflash, id;

    //read the message id
    id = ReadByte(&networkmessage);
    //if it is a muzzle flash
    if (id == svc_muzzleflash)
    {
        //read entity number causing the muzzleflash
        ent = ReadShort(&networkmessage);
        //read muzzleflash number
        muzzleflash = ReadByte(&networkmessage);
        //check for valid muzzleflash
        if (muzzleflash >= 0 && muzzleflash < MAX_MUZZLEFLASHES)
        {
            //if the muzzle flash isn't silenced
            if (!(muzzleflash & MZ_SILENCED))
            {
                //if there is a sound for this muzzle flash
                if (muzzleflashsoundindex[muzzleflash])
                {
                    BotLib_BotAddSound(DF_NUMBERENT(ent), CHAN_AUTO,
                        muzzleflashsoundindex[muzzleflash], 1.0f, ATTN_NORM, 0);
                    //gi.dprintf("multicast: mf %d: sound %d, %s\n", muzzleflash, muzzleflashsoundindex[muzzleflash], soundindexes[muzzleflashsoundindex[muzzleflash]]);
                } //end if
            } //end if
        } //end if
    } //end if
    BotWriteMessage(&networkmessage);
    newgameimport.multicast(origin, to);
    BotClearMessage();
} //end of the function Bot_multicast
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005B4D..10005B9D
// gamei386.so: 0007A684..0007A70F
void Bot_unicast(edict_t *ent, qboolean reliable)
{
    if (ent->flags & FL_BOT)
    {
#ifdef BOT_DEBUG
        char *ptr;
        ptr = NULL;
        *ptr = 0;
#endif //BOT_DEBUG
        gi.dprintf("WARNING: tried to use unicast for a bot");
        BotClearMessage();
        return;
    } //end else
    if (NobodyThere(ent))
    {
        BotClearMessage();
        return;
    } //end if
    if (reliable) PrintsMakeRoom(ent, networkmessage.writebyte);
    BotWriteMessage(&networkmessage);
    newgameimport.unicast(ent, reliable);
    BotClearMessage();
} //end of the function Bot_unicast
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005B9D..10005BD9
// gamei386.so: 0007A710..0007A760
void Bot_WriteChar(int c)
{
    unsigned char *p;

    if (c < -128 || c > 127)
    {
        newgameimport.dprintf("WARNING: Bot_WriteChar: range error");
    } //end if
    if (!(p = BotMessageSpace(1)))
        return;
    p[0] = c;
    networkmessage.writebyte += 1;
} //end of the function Bot_WriteChar
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005BD9..10005C11
// gamei386.so: 0007A760..0007A796
void Bot_WriteByte(int c)
{
    unsigned char *p;

    if (c < 0 || c > 255)
    {
        //NOTE: in target_laser_think: gi.WriteByte (self->s.skinnum); the
        // skin number is a LONG value this causes a write byte out of range
        // error
        //newgameimport.dprintf("WARNING: Bot_WriteByte: range error");
        c = 0;
    } //end if
    if (!(p = BotMessageSpace(1)))
        return;
    p[0] = c;
    networkmessage.writebyte += 1;
} //end of the function Bot_WriteByte
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005C11..10005C73
// gamei386.so: 0007A798..0007A7F3
void Bot_WriteShort(int c)
{
    unsigned char *p;

    if (c < (short)0x8000 || c > (short)0x7fff)
    {
        //NOTE: I guess somewhere in the original id code is some sort of bug
        // that causes a WriteShort out of range error
        //newgameimport.dprintf("WARNING: Bot_WriteShort: range error");
        c = 0;
    } //end if
    if (!(p = BotMessageSpace(2)))
        return;
    p[0] = c & 0xff;
    p[1] = c >> 8;
    networkmessage.writebyte += 2;
} //end of the function Bot_WriteShort
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005C73..10005D08
// gamei386.so: 0007A7F4..0007A87E
void Bot_WriteLong(int c)
{
    unsigned char *p;

    if (!(p = BotMessageSpace(4)))
        return;
    p[0] = c&0xff;
    p[1] = (c>>8)&0xff;
    p[2] = (c>>16)&0xff;
    p[3] = c>>24;
    networkmessage.writebyte += 4;
} //end of the function Bot_WriteLong
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005D08..10005D47
// gamei386.so: 0007A880..0007A8BA
void Bot_WriteFloat(float f)
{
    unsigned char *p;
    int c;

    c = LittleLong(*(int *) &f);

    if (!(p = BotMessageSpace(4)))
        return;
    memcpy(p, &c, 4);
    networkmessage.writebyte += 4;
} //end of the function Bot_WriteFloat
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005D47..10005DAD
// gamei386.so: 0007A8BC..0007A91F
void Bot_WriteString(const char *s)
{
    unsigned char *p;
    size_t len;

    //the string and its terminator, in one bounds check.  This was a bare
    //strcpy into the buffer at whatever offset writebyte held, and the only
    //length any caller passes is its own -- gi.WriteString of a scoreboard
    //page is over 1400 bytes on its own.
    len = s ? strlen(s) + 1 : 1;
    if (len > MAX_NETWORKMESSAGE)
        len = MAX_NETWORKMESSAGE;
    if (!(p = BotMessageSpace(len)))
        return;
    if (s)
    {
        memcpy(p, s, len - 1);
    } //end if
    p[len - 1] = 0;
    networkmessage.writebyte += len;
} //end of the function Bot_WriteString
//===========================================================================
// one coordinate, as the engine writes it: a level can be larger with
// g_protocol_extensions 1, and what does not fit into 15 bits takes three bytes
// then, with the lowest one set
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
static void Bot_WriteCoord(int c)
{
#if USE_NEW_GAME_API
    unsigned char *p;
    unsigned int v;

    if (game.csr.extended)
    {
        v = (unsigned int) c << 1;
        if (c >= -0x4000 && c <= 0x3fff)
        {
            if (!(p = BotMessageSpace(2)))
                return;
            p[0] = v & 0xff;
            p[1] = (v >> 8) & 0xff;
            networkmessage.writebyte += 2;
            return;
        } //end if
        if (!(p = BotMessageSpace(3)))
            return;
        p[0] = (v & 0xff) | 1;
        p[1] = (v >> 8) & 0xff;
        p[2] = (v >> 16) & 0xff;
        networkmessage.writebyte += 3;
        return;
    } //end if
#endif
    Bot_WriteShort(c);
} //end of the function Bot_WriteCoord
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005DAD..10005DFF
// gamei386.so: 0007A920..0007AA55
void Bot_WritePosition(const vec3_t pos)
{
    int i;

    for (i = 0; i < 3; i++)
        Bot_WriteCoord((int)(pos[i] * 8));
} //end of the function Bot_WritePosition
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005DFF..10005E25
// gamei386.so: 0007AA58..0007AABA
void Bot_WriteAngle(float f)
{
    Bot_WriteByte(((int)f*256/360) & 255);
} //end of the function Bot_WriteAngle
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005E25..10005EED
// gamei386.so: 0007AABC..0007AB8E
void Bot_WriteDir(const vec3_t dir)
{
    int j, maxdotindex;
    float dot, maxdot;
    vec3_t v;

    if (!dir)
    {
        Bot_WriteByte(0);
        return;
    } //end if
    VectorCopy(dir, v);
    VectorNormalize(v);
    maxdot = -999999.0f;
    maxdotindex = -1;
    for (j = 0; j < NUMVERTEXNORMALS; j++)
    {
        dot = DotProduct (v, avertexnormals[j]);
        if (dot > maxdot)
        {
            maxdot = dot;
            maxdotindex = j;
        } //end if
    } //end for
    Bot_WriteByte(maxdotindex);
} //end of the function Bot_WriteDir
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005EED..10005F2F
// gamei386.so: 0007AB90..0007ABD3
int Bot_argc(void)
{
    int i;

    for (i = 0; i < MAX_COMMANDARGUMENTS; i++)
    {
        if (!commandarguments[i]) break;
    } //end for
    if (i) return i;
    else return newgameimport.argc();
} //end of the function Bot_argc
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005F2F..10005F5A
// gamei386.so: 0007ABD4..0007AC08
char *Bot_argv(int n)
{
    //NOTE: only for a command of a bot's or of the game's own.  Somebody else's can have more
    //          arguments than there is room for here, and this read whatever comes after them:
    //          `talkto` sent the server's memory to another player
    if (commandarguments[0])
    {
        //and the engine has nothing that belongs to it, only the last command of a client
        if (n < 0 || n >= MAX_COMMANDARGUMENTS || !commandarguments[n]) return "";
        return commandarguments[n];
    } //end if
    return newgameimport.argv(n);
} //end of the function Bot_argv
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005F5A..10005F75
// gamei386.so: 0007AC08..0007AC3F
char *Bot_args(void)
{
    if (commandarguments[0]) return commandline;
    return newgameimport.args();
} //end of the function Bot_args
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
/*
// gamex86.dll: absent
// gamei386.so: absent
cvar_t *Bot_cvar(char *var_name, char *value, int flags)
{
    lastcreatedcvar = newgameimport.cvar(var_name, value, flags);
    return lastcreatedcvar;
} //end of the function Bot_cvar*/
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// NOT in the real image: this SDK path was cut, and the mod precaches its
// runes from its own rune TU.
#if 0
// gamex86.dll: absent
// gamei386.so: absent
void OSP_PrecacheCTFRunes(void)
{
    modelindexes[TECH1_INDEX] = TECH1_MODEL;
    modelindexes[TECH2_INDEX] = TECH2_MODEL;
    modelindexes[TECH3_INDEX] = TECH3_MODEL;
    modelindexes[TECH4_INDEX] = TECH4_MODEL;
    modelindexes[TECH5_INDEX] = TECH5_MODEL;
} //end of the function OSP_PrecacheCTFRunes
#endif
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10005F75..10006090
// gamei386.so: 0007AC40..0007ADF7
void BotRedirectGameImport(void)
{
    //copy the import structure
    memcpy(&newgameimport, &gi, sizeof(game_import_t));
    //replace some of the import functions
    gi.cprintf = Bot_cprintf;
    gi.bprintf = Bot_bprintf;
    gi.centerprintf = Bot_centerprintf;
    gi.sound = Bot_sound;

    gi.modelindex = Bot_modelindex;
    gi.soundindex = Bot_soundindex;
    gi.imageindex = Bot_imageindex;
    gi.setmodel = Bot_setmodel;

    gi.multicast = Bot_multicast;
    gi.unicast = Bot_unicast;
    gi.WriteByte = Bot_WriteByte;
    gi.WriteShort = Bot_WriteShort;
    gi.WriteChar = Bot_WriteChar;
    gi.WriteByte = Bot_WriteByte;
    gi.WriteShort = Bot_WriteShort;
    gi.WriteLong = Bot_WriteLong;
    gi.WriteFloat = Bot_WriteFloat;
    gi.WriteString = Bot_WriteString;
    gi.WritePosition = Bot_WritePosition;
    gi.WriteDir = Bot_WriteDir;
    gi.WriteAngle = Bot_WriteAngle;

    gi.argc = Bot_argc;
    gi.argv = Bot_argv;
    gi.args = Bot_args;
//  gi.cvar = Bot_cvar;
    //clear the command arguments
    BotClearCommandArguments();

} //end of the function BotRedirectGameImport

#endif //BOT
