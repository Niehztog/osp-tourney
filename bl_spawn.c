//===========================================================================
//
// Name:                bl_spawn.c
// Function:        spawning of bots
// Programmer:      Mr Elusive (MrElusive@demigod.demon.nl)
// Last update: 1999-02-10
// Tab Size:        3
//===========================================================================

#include "g_local.h"

#ifdef BOT

#include "bl_main.h"
#include "bl_redirgi.h"
#include "bl_botcfg.h"

int old_botcount = -1;


//#define TOURNEY

#ifdef TOURNEY
extern int bots_votedin;
extern int old_botcount;
#endif


void ClientBegin(edict_t *ent);
void ClientUserinfoChanged(edict_t *ent, char *userinfo);
void ClientDisconnect(edict_t *ent);

typedef struct queuedbot_s
{
    int count;
    char library[MAX_PATH];
    char userinfo[MAX_INFO_STRING];
    edict_t *ent;
    struct queuedbot_s *next;
} queuedbot_t;

queuedbot_t *queuedbots;

//===========================================================================
// searches a client entity that a bot can have from top to bottom
//
// Parameter:               -
// Returns:                 the free client edict, NULL if there is none
// Changes Globals:     -
//===========================================================================
static edict_t *FreeClientEdict(void)
{
    int i;
    edict_t *cl_ent;

    for (i = game.maxclients-1; i >= 0; i--)
    {
        cl_ent = g_edicts + 1 + i;
        if (cl_ent->inuse) continue;
        //a client that was thrown out may still be there
        if (game.clients[i].resp.osp_out_frames) continue;
        //and somebody who is loading has yet to arrive
        if (OSP_isLoading(cl_ent)) continue;
        return cl_ent;
    } //end for
    return NULL;
} //end of the function FreeClientEdict
//===========================================================================
// spawns a client entity, initializes the edict and sets the pointer
// to the gclient_t structure
//
// Parameter:               -
// Returns:                 the spawned free client edict
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006090..10006127
// gamei386.so: 0007ADF8..0007AEBF
edict_t *G_SpawnClient(void)
{
    edict_t *cl_ent;

    cl_ent = FreeClientEdict();
    if (!cl_ent) return NULL;
    memset(cl_ent, 0, sizeof(*cl_ent));
    G_InitEdict(cl_ent);
    cl_ent->client = &game.clients[cl_ent-g_edicts-1];
    return cl_ent;
} //end of the function G_SpawnClient
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006127..1000616A
// gamei386.so: 0007AEC0..0007AF09
void G_FreeClientEdict(edict_t *ent)
{
    ent->s.modelindex = 0;
    ent->solid = SOLID_NOT;
    ent->inuse = false;
    ent->classname = "disconnected";
    ent->client->pers.connected = false;
} //end of the function G_FreeClientEdict
//===========================================================================
// the entity will become a bot
//
// Parameter:               lib             : library the bot will use
// Returns:                 -
// Changes Globals:     botglobals.states
//                              botglobals.numbots
//===========================================================================
// gamex86.dll: 1000616A..10006215
// gamei386.so: 0007AF0C..0007AFB5
void BotBecome(edict_t *ent, bot_library_t *lib)
{
    bot_state_t *bs;

    //remove bot flag before calling ClientConnect to make sure
    //BotMoveToFreeClientEdict won't be called there
    ent->flags &= ~FL_BOT;
    //begin
    ClientBegin(ent);
    //set the bot flag
    ent->flags |= FL_BOT;
    //get pointer to the bot state structure
    bs = &botglobals.botstates[DF_ENTCLIENT(ent)];
    //clear the bot state
    memset(bs, 0, sizeof(bot_state_t));
    //set botstate active flag
    bs->active = true;
    //pointer to the library used by the bot
    bs->library = lib;
    //one extra bot
    botglobals.numbots++;
    //setup the bot client in the library
    BotLib_BotSetupClient(ent, ent->client->pers.userinfo);
} //end of the function BotBecome
//===========================================================================
// destroy the given bot
//
// Parameter:               bot             : bot to destroy
// Returns:                 -
// Changes Globals:     botglobals.botstates
//                              botglobals.numbots
//===========================================================================
// gamex86.dll: 10006215..10006337
// gamei386.so: 0007AFB8..0007B111
void BotDestroy(edict_t *bot)
{
    bot_state_t *bs;

    if (!(bot->flags & FL_BOT)) return;
    if (!bot->client) return;
    //shutdown the bot client in the library
    BotLib_BotShutdownClient(bot);
    //remove bot flag before disconnecting to prevent printing messages to
    //the bot library
    bot->flags &= ~FL_BOT;
    //disconnect the client
    ClientDisconnect(bot);
    bot->flags &= ~FL_BOTCLIENT;
    //pointer to the bot state
    bs = &botglobals.botstates[DF_ENTCLIENT(bot)];
    //remove botstate active flag
    bs->active = false;
    //clear the entity
    memset(bot, 0, sizeof(*bot));
    //pointer to gclient_t structure
    bot->client = &game.clients[bot-g_edicts-1];
    //clear the gclient_t structure
    memset(bot->client, 0, sizeof(gclient_t));
    //a shot of the bot's may still be in the air, and team 0 has nothing to do with it
    bot->client->resp.team = 2;
    //NOTE: ClientDisconnect has counted the bots that are left.  This took one more off,
    //          and with only one left the game knew of none and let it stand still
    //free the library used by the bot
    BotFreeLibrary(bs->library);
    //remove library pointer
    bs->library = NULL;
    //free up the client edict
    G_FreeClientEdict(bot);
} //end of the function BotDestroy
//===========================================================================
// create a bot with the given user info
//
// Parameter:               userinfo            : userinfo for the bot to create
//                              lib             : library the bot will use
// Returns:                 created bot
// Changes Globals:     botglobals.states
//                              botglobals.numbots
//===========================================================================
// gamex86.dll: 10006337..100064B3
// gamei386.so: 0007B114..0007B2B5
edict_t *BotCreate(char *userinfo, bot_library_t *lib)
{
    edict_t *ent;
    bot_state_t *bs;

    //spawn a client entity
    ent = G_SpawnClient();
    //check if there was a free client entity
    if (!ent) return NULL;
    //remove bot flag before calling ClientConnect to make sure
    //BotMoveToFreeClientEdict won't be called there
    ent->flags &= ~FL_BOT;
    ent->flags |= FL_BOTCLIENT;
    //connect the client
    //NOTE: set entity inuse flag to false because the bot isn't spawned
    //          from a savegame
    ent->inuse = false;
    if (!ClientConnect(ent, userinfo))
    {
        //free the client edict
        G_FreeClientEdict(ent);
        return NULL;
    } //end if
    //set the inuse flag after connecting
    ent->inuse = true;
    //set the bot flag
    ent->flags |= FL_BOT;
    //get pointer to the bot state structure
    bs = &botglobals.botstates[DF_ENTCLIENT(ent)];
    //clear the bot state
    memset(bs, 0, sizeof(bot_state_t));
    //set botstate active flag
    bs->active = true;
    //pointer to the library used by the bot
    bs->library = lib;
    //setup the bot client in the library
    //NOTE: call after the bs->library pointer is set
    if (!BotLib_BotSetupClient(ent, userinfo))
    {
        //remove botstate active flag
        bs->active = false;
        //clear the entity
        memset(ent, 0, sizeof(*ent));
        //pointer to gclient_t structure
        ent->client = &game.clients[ent-g_edicts-1];
        //clear the gclient_t structure
        memset(ent->client, 0, sizeof(gclient_t));
        //remove library pointer
        bs->library = NULL;
        //free the client edict
        G_FreeClientEdict(ent);
        return NULL;
    } //end if
    //
    //memcpy(ent->client->pers.userinfo, userinfo, MAX_INFO_STRING);
    //
#ifdef ROCKETARENA
    if (ra->value)
    {
        ent->client->resp.context = (int) atof(Info_ValueForKey(userinfo, "arena"));
        ent->client->ra_time = 0;
    } //end if
#endif //ROCKETARENA
    //one extra bot
    botglobals.numbots++;
    //
    return ent;
} //end of the function CreateBot
//===========================================================================
// move the given bot from it's current client edict_t to a free one
// returns true if the bot is moved otherwise returns false
//
// Parameter:               bot             : bot to move
// Returns:                 boolean depending on a succesfull move
// Changes Globals:     botglobals.botstates
//===========================================================================
// gamex86.dll: 100064B3..10006654
// gamei386.so: 0007B2B8..0007B46A
bool BotMoveToFreeClientEdict(edict_t *bot)
{
    edict_t *newcl;
    gclient_t *client;
    char *skin;
    int i, oldnum, newnum;

    if (!bot->inuse) return true;
    if (!(bot->flags & FL_BOT)) return true;
    //spawn a free client edict
    newcl = G_SpawnClient();
    //if there isn't a free client edict available
    if (!newcl) return false;
    oldnum = DF_ENTCLIENT(bot);
    newnum = DF_ENTCLIENT(newcl);
    //shutdown the bot client in the library
    //NOTE: after BotMoveClient the original library still takes the bot for the
    //          old client, so it's set up again below or it would never move again
    BotLib_BotShutdownClient(bot);
    //the server's links to the bot can't be copied
    gi.unlinkentity(bot);
    //copy the contents of the gclient_t structure
    client = newcl->client;
    memcpy(client, bot->client, sizeof(gclient_t));
    //copy the bot to the new client edict, but not the pointer to the old gclient_t
    memcpy(newcl, bot, sizeof(edict_t));
    newcl->client = client;
    newcl->s.number = DF_ENTNUMBER(newcl);
    //the low byte says whose skin a player model has
    if (newcl->s.modelindex == MODELINDEX_PLAYER)
        newcl->s.skinnum = (newcl->s.skinnum & ~0xff) | newnum;
    gi.linkentity(newcl);
    //whatever belongs to the bot, follows it or waits with it goes on doing so
    for (i = game.maxclients + 1; i < globals.num_edicts; i++)
    {
        if (g_edicts[i].owner == bot) g_edicts[i].owner = newcl;
    } //end for
    for (i = 0; i < game.maxclients; i++)
    {
        if (game.clients[i].chase_target == bot) game.clients[i].chase_target = newcl;
        if (game.clients[i].osp_t03c == bot) game.clients[i].osp_t03c = newcl;
    } //end for
    for (i = 0; i < p_ordered; i++)
    {
        if (p_order[i] == oldnum) p_order[i] = newnum;
    } //end for
    EntityListMove(bot, newcl);
    //move the bot state
    botglobals.botstates[newnum] = botglobals.botstates[oldnum];
    memset(&botglobals.botstates[oldnum], 0, sizeof(bot_state_t));
    //clear the edict and the gclient_t structure the bot was using
    memset(bot->client, 0, sizeof(gclient_t));
    memset(bot, 0, sizeof(edict_t));
    //pointer to gclient_t structure
    bot->client = &game.clients[oldnum];
    //free up the client edict
    G_FreeClientEdict(bot);
    //the name and skin move as well
    //NOTE: the skin in force isn't known if the bot spawned for the first time while
    //          client_infochange still kept it from changing anything
    skin = client->resp.osp_r0f4;
    if (!skin[0]) skin = Info_ValueForKey(client->pers.userinfo, "skin");
    gi.configstring(game.csr.playerskins + oldnum, "");
    gi.configstring(game.csr.playerskins + newnum, va("%s\\%s", client->pers.netname, skin));
    //setup the bot client in the library
    if (!BotLib_BotSetupClient(newcl, client->pers.userinfo)) BotDestroy(newcl);
    //there is room for somebody else
    return true;
} //end of the function BotMoveToFreeClientEdict
//===========================================================================
// spawn bots after level changes
// called from SpawnEntities in g_spawn.c
// ClientConnect for real clients is called after SpawnEntities is executed
// so the bot will be moved to another client edict when new clients come
// into the game during the level change
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     botglobals.botstates
//                              botglobals.numbots
//===========================================================================
// gamex86.dll: 10006654..100066F4
// gamei386.so: 0007B46C..0007B502
void BotSpawn(void)
{
    int i;
    edict_t *cl_ent;

    for (i = 0; i < game.maxclients; i++)
    {
        //if the bot state was in use
        if (botglobals.botstates[i].active)
        {
            cl_ent = DF_CLIENTENT(i);
            //set started to false
            botglobals.botstates[i].started = false;
            //entity is used
            cl_ent->inuse = true;
            //set the bot flags
            //NOTE: the edict is new on every level, and FL_BOTCLIENT is what the bots are
            //          counted by
            cl_ent->flags |= FL_BOT | FL_BOTCLIENT;
            //set user info because Quake2 likes to remove it for fake clients
            ClientUserinfoChanged(cl_ent, cl_ent->client->pers.userinfo);
            //the bots stand still if the game doesn't know of any
            botglobals.numbots++;
        } //end if
    } //end for
} //end of the function BotSpawn
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100066F4..100066F9
// gamei386.so: 0007B504..0007B509
void ShowLoadImage(edict_t *ent)
{
#ifndef TOURNEY
    char loadstring[1400];

    if (!ent->client) return;
    sprintf(loadstring, "xv 104 yv 128 picn loading");
    SendStatusBar(ent, loadstring);
    ent->client->showloading = true;
#endif //TOURNEY
} //end of the function ShowLoadImage
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================

// gamex86.dll: 100066F9..100066FE
// gamei386.so: 0007B50C..0007B511
void RemoveLoadImage(edict_t *ent)
{
#ifndef TOURNEY
    if (!ent->client) return;
    //
    if (!ent->client->showmenu)
    {
        //clear the image by drawing the status bar
        if (deathmatch->value) SendStatusBar(ent, dm_statusbar);
        else SendStatusBar(ent, single_statusbar);
    } //end if
    ent->client->showloading = false;
#endif //TOURNEY
} //end of the function RemoveLoadImage
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 100066FE..10006796
// gamei386.so: 0007B514..0007B5AC
void AddBotToQueue(edict_t *ent, char *library, char *userinfo)
{
    queuedbot_t *bot;

    gi.dprintf("loading...\n");
    if (ent) ShowLoadImage(ent);
    bot = gi.TagMalloc(sizeof(queuedbot_t), TAG_GAME);
    bot->ent = ent;
    bot->count = 2;
    Q_strlcpy(bot->library, library, sizeof(bot->library));
    Q_strlcpy(bot->userinfo, userinfo, sizeof(bot->userinfo));

    bot->next = queuedbots;
    queuedbots = bot;
} //end of the function AddBotToQueue
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006796..1000689A
// gamei386.so: 0007B5AC..0007B68D
void AddQueuedBots(void)
{
    queuedbot_t *bot;
    bot_library_t *lib;
    edict_t *botent;

    if (queuedbots)
    {
        if (queuedbots->count-- <= 0)
        {
            bot = queuedbots;
            queuedbots = queuedbots->next;
            //load the default library
            lib = BotUseLibrary(bot->library);
            if (!lib)
            {
                gi.cprintf(bot->ent, PRINT_HIGH, "%s not available\n", bot->library);
            } //end if
            else
            {
                botent = BotCreate(bot->userinfo, lib);
                if (!botent)
                {
                    gi.cprintf(bot->ent, PRINT_HIGH, "can't create bot, maxclients = %d\n", game.maxclients);
                    //free the library used by the bot
                    BotFreeLibrary(lib);
                } //end if
            } //end else
            if (bot->ent) RemoveLoadImage(bot->ent);
            gi.TagFree(bot);
        } //end if
    } //end if
} //end of the function AddQueuedBots
//===========================================================================
// how many bots are on their way
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
int BotsQueued(void)
{
    int count;
    queuedbot_t *bot;

    for (count = 0, bot = queuedbots; bot; bot = bot->next) count++;
    return count;
} //end of the function BotsQueued
//===========================================================================
// returns true if there is a client with the given name, or a bot with it waits to come
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 1000689A..1000690A
// gamei386.so: 0007B690..0007B707
bool ClientNameExists(char *name)
{
    int i;
    edict_t *cl_ent;
    queuedbot_t *bot;

    for (i = 0; i < game.maxclients; i++)
    {
        cl_ent = g_edicts + 1 + i;
        if (cl_ent->inuse)
        {
            if (Q_strcasecmp(cl_ent->client->pers.netname, name) == 0)
            {
                return true;
            } //end if
        } //end if
    } //end for
    for (bot = queuedbots; bot; bot = bot->next)
    {
        if (Q_strcasecmp(Info_ValueForKey(bot->userinfo, "name"), name) == 0) return true;
    } //end for
    return false;
} //end of the function ClientNameExists
#ifdef TOURNEY
//===========================================================================
// gives a bot a name that nobody else has: Zero, Zero0, Zero1, ...
//
// The name was copied into 32 characters, whatever its length.  And the number was only one
// character, so that the twelfth of a name had a ';' in it, and then no name at all.
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
static void BotUniqueName(char *name, size_t size, const char *wanted)
{
    char number[16], base[16];
    int i, len;

    //a client's name has no more characters than this
    Q_strlcpy(base, wanted, sizeof(base));
    Q_strlcpy(name, base, size);
    for (i = 0; ClientNameExists(name); i++)
    {
        len = Q_snprintf(number, sizeof(number), "%d", i);
        Q_snprintf(name, size, "%.*s%s", (int)sizeof(base) - 1 - len, base, number);
    } //end for
} //end of the function BotUniqueName
#endif //TOURNEY
//===========================================================================
// add a deathmatch bot
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 1000690A..10006B53
// gamei386.so: 0007B708..0007BB2B
void BotAddDeathmatch(edict_t *ent)
{
    char uinfo[MAX_INFO_STRING];
    int max, i;
#ifdef TOURNEY
    char bname[16];
#endif

    if (!stricmp(gi.argv(0), "sv"))
    {
        max = 6;
        i = 1;
    } //end if
    else
    {
        max = 5;
        i = 0;
    } //end else
    //need at least 6 parmeters (command name incuded)
    if (gi.argc() < max)
    {
        gi.cprintf(ent, PRINT_HIGH, "too few parameters\n");
        gi.cprintf(ent, PRINT_HIGH, 
                        "Usage:   addbot <name> <skin> <charfile> <charname>\n"
                        "Example: addbot brianna female/brianna char.c Brianna\n"
                        "\n"
                        "<name>     = name of the bot\n"
                        "<skin>     = skin of the bot\n"
                        "<charfile> = character file\n"
                        "<charname> = character name\n");
        return;
    } //end if

    memset(uinfo, 0, MAX_INFO_STRING);
#ifdef TOURNEY
    BotUniqueName(bname, sizeof(bname), gi.argv(i+1));
#else
    if (ClientNameExists(gi.argv(i+1)))
    {
        gi.cprintf(ent, PRINT_HIGH, "client name %s is already used\n", gi.argv(i+1));
        return;
    } //end if
#endif //TOURNEY
#ifdef TOURNEY
    Info_SetValueForKey(uinfo, "name", bname);
#else
    Info_SetValueForKey(uinfo, "name", gi.argv(i+1));
#endif //TOURNEY
    Info_SetValueForKey(uinfo, "skin", gi.argv(i+2));
    Info_SetValueForKey(uinfo, "charfile", gi.argv(i+3));
    Info_SetValueForKey(uinfo, "charname", gi.argv(i+4));
    //
#ifdef ROCKETARENA
    if (ra->value)
    {
        if (arena->value > 0 && arena->value <= RA2_NumArenas())
        {
            Info_SetValueForKey(uinfo, "arena", arena->string);
        } //end if
        else Info_SetValueForKey(uinfo, "arena", "1");
    } //end if
#endif //ROCKETARENA
    //
#ifdef ZOID
    if (ctf->value)
    {
        Info_SetValueForKey(uinfo, "ctfteam", gi.cvar("botctfteam", "0", 0)->string);
    } //end if
#endif //ZOID
    //load the default library
    /*
    bot_library_t *lib;
    edict_t *bot;

    lib = BotUseLibrary(gi.argv(1));
    if (!lib)
    {
        str = "%s not available\n";
        if (ent) gi.cprintf(ent, PRINT_HIGH, str, gi.argv(1));
        else gi.dprintf(str, gi.argv(1));
        return;
    } //end if
    bot = BotCreate(uinfo, lib);
    if (!bot)
    {
        str = "can't create bot, maxclients = %d\n";
        if (ent) gi.cprintf(ent, PRINT_HIGH, str, game.maxclients);
        else gi.dprintf(str, game.maxclients);
        //free the library
        BotFreeLibrary(lib);
        return;
    } //end if*/
#if defined(WIN32) || defined(_WIN32)
    AddBotToQueue(ent, gi.cvar("botlib", "gladiator.dll", 0)->string, uinfo);
#else
    AddBotToQueue(ent, gi.cvar("botlib", "gladi386.so", 0)->string, uinfo);
#endif
} //end of the function AddDeathmatchBot
//===========================================================================
// become a bot
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006B53..10006BE5
// gamei386.so: 0007BB2C..0007BC71
void BotBecomeDeathmatch(edict_t *ent)
{
    bot_library_t *lib;

    //need at least 1 parmeters (command name incuded)
    if (gi.argc() < 1)
    {
        gi.cprintf(ent, PRINT_HIGH,
                        "Usage:   becomebot\n"
                        "Example: becomebot\n");
        return;
    } //end if

    //load the default library
#if defined(WIN32) || defined(_WIN32)
    lib = BotUseLibrary(gi.cvar("botlib", "gladiator.dll", 0)->string);
#else
    lib = BotUseLibrary(gi.cvar("botlib", "gladi386.so", 0)->string);
#endif
    if (!lib)
    {
        gi.cprintf(ent, PRINT_HIGH, "%s not available\n", gi.cvar("botlib", "", 0)->string);
        return;
    } //end if
    BotBecome(ent, lib);
} //end of the function BotBecomeDeathmatchBot
//===========================================================================
// add a deathmatch bot
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================

/*QUAKED bot (0 .5 .8) ?
Spawns a bot.

"name"          name
"skin"          skin
"charfile"      file which contains the bot character
"charname"      name of the bot character
*/

// gamex86.dll: 10006BE5..10006C27
// gamei386.so: 0007BC74..0007BCBF
void SP_bot(edict_t *self)
{
    BotStoreClientCommand("sv", "addbot", st.name, st.skin, st.charfile, st.charname, NULL);
    BotAddDeathmatch(NULL);
    BotClearCommandArguments();
} //end of the function SP_bot
//===========================================================================
// remove a deathmatch bot
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006C27..10006D3D
// gamei386.so: 0007BCC0..0007BDDB
void BotRemoveDeathmatch(edict_t *ent)
{
    int i;
    edict_t *cl_ent;
    char *name;

    //
    if (!stricmp(gi.argv(0), "sv")) i = 2;
    else i = 1;
    //check if there's a name available
    if (gi.argc() > i) name = gi.argv(i);
    else name = NULL;
    //
    for (i = 0; i < game.maxclients; i++)
    {
        cl_ent = g_edicts + 1 + i;
        if (!cl_ent->inuse) continue;
        if (cl_ent->flags & FL_BOT)
        {
            if (!name || (Q_strcasecmp(cl_ent->client->pers.netname, name) == 0))
            {
                BotDestroy(cl_ent);
                return;
            } //end if
        } //end if
    } //end for
    if (name) gi.cprintf(ent, PRINT_HIGH, "No bot found with name %s\n", name);
    else gi.cprintf(ent, PRINT_HIGH, "No bots found to remove!\n");
} //end of the functoin BotRemoveDeathmatch
//===========================================================================
//
// Parameter:               -
// Returns:                 -
// Changes Globals:     -
//===========================================================================
// gamex86.dll: 10006D3D..10006F90
// gamei386.so: 0007BDDC..0007C031
void CheckMinimumPlayers(void)
{
    cvar_t *minplayers;
    edict_t *cl_ent;
    queuedbot_t *bot;
    int i, numplayers, numbots;
    // The local is spelled after the cvar it holds, this tree's convention.
    cvar_t *bots_autoload;
    char buf[32];

#ifndef TOURNEY
    minplayers = gi.cvar("minimumplayers", "0", 0);
#else
    minplayers = gi.cvar("bots_minplayers", "0", 0);
    bots_autoload = gi.cvar("bots_autoload", "0", 0);
#endif

    if (!minplayers->value) return;
    //
    if (level.framenum & 31) return;
#ifdef ROCKETARENA
    //only in dm or ctf
    if (ra->value) return;
#endif //ROCKETARENA
    //count the number of players and the number of bots
    numplayers = 0;
    numbots = 0;
    for (i = 0; i < game.maxclients; i++)
    {
        cl_ent = g_edicts + 1 + i;
        if (!cl_ent->inuse) continue;
#ifdef OBSERVER
        if (cl_ent->flags & FL_OBSERVER) continue;
#endif //OBSERVER
#ifdef TOURNEY
        if(!cl_ent->client || cl_ent->client->resp.entered != ENTERED_ENTERED)
            continue;
#endif //TOURNEY
        numplayers++;
        if (cl_ent->flags & FL_BOT) numbots++;
    } //end for
    //add the queued bots to the bot count
    for (bot = queuedbots; bot; bot = bot->next)
    {
        numbots++;
    } //end for
    //
#ifdef TOURNEY
    // The bots_autoload == 4 case is its OWN arm, not the first half of one
    // `||`; the removebot arm's own test is a wrap, not a guard-return.
    if ((int)bots_autoload->value == 4 && numbots < (int)minplayers->value)
    {
        if (!FreeClientEdict()) return; //it comes when there is room
        if (!AddRandomBot(NULL))
        {
            sprintf(buf, "%d", numbots);
            gi.cvar_set("bots_minplayers", buf);
        } //end if
        old_botcount = numbots;
    } //end if
    else if (((numplayers - bots_votedin - 1) < (int)minplayers->value) &&
      (numplayers < (int)game.maxclients) && numbots < (int)minplayers->value &&
      old_botcount != numbots)
#else
    if (numplayers < minplayers->value)
#endif //TOURNEY
    {
        if (!FreeClientEdict()) return;
        if (!AddRandomBot(NULL))
        {
            sprintf(buf, "%d", numbots);
            gi.cvar_set("bots_minplayers", buf);
        } //end if
        old_botcount = numbots;
    } //end if
    else
    {
        if ((numplayers - bots_votedin - 1) > (int)minplayers->value)
        {
            if (numbots > 0) BotServerCommand("sv", "removebot", NULL);
            old_botcount = numbots;
        } //end if
    } //end else
} //end of the function CheckMinimumPlayers

#endif //BOT
