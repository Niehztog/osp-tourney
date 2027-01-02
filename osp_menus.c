// osp_menus.c -- <INVENTED FILENAME>. The mod's pop-up menu callbacks.
//
// Thirteen pmenu_t tables (id CTF's p_menu.c engine) and the callbacks behind
// their entries: an opener per menu, an `OSP_update*Menu` per menu that
// rebuilds the entry text for one client, and a leaf callback per selectable
// line.  The `m_mode` global picks team play from plain DM, which is what
// decides whether "back" goes to Team_Menu or RegDM_Menu.

#include "g_local.h"
#include "bl_main.h"
#include "bl_botcfg.h"
#include "bl_redirgi.h"

pmenu_t Team_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Teamplay Mode ]",                       PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*Join Team A 1234567890",                 PMENU_ALIGN_LEFT,    NULL, OSP_joinTeam_menu },
    { NULL,                                      PMENU_ALIGN_RIGHT,   NULL, NULL },
    { "*Join Team B 1234567890",                 PMENU_ALIGN_LEFT,    NULL, OSP_joinTeam_menu },
    { NULL,                                      PMENU_ALIGN_RIGHT,   NULL, NULL },
    { "*Admin Menu",                             PMENU_ALIGN_LEFT,    NULL, OSP_returnMainAdmin_menu },
    { "*Voting Menu",                            PMENU_ALIGN_LEFT,    NULL, OSP_voteMenu },
    { "*Enter Observer Mode",                    PMENU_ALIGN_LEFT,    NULL, OSP_changeObserve },
    { "*Enter Chasecam Mode",                    PMENU_ALIGN_LEFT,    NULL, OSP_changeChase },
    { "*Player ID",                              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Change HUD Layout",                      PMENU_ALIGN_LEFT,    NULL, OSP_changeHUD },
    { "*Help",                                   PMENU_ALIGN_LEFT,    NULL, OSP_helpMenu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t RegDM_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Regular DM Mode ]",                     PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Enter the Game",                         PMENU_ALIGN_LEFT,    NULL, OSP_dmReturn_menu },
    { "*Voting Menu",                            PMENU_ALIGN_LEFT,    NULL, OSP_voteMenu },
    { "*Admin Menu",                             PMENU_ALIGN_LEFT,    NULL, OSP_returnMainAdmin_menu },
    { "*Enter Observer Mode",                    PMENU_ALIGN_LEFT,    NULL, OSP_changeObserve },
    { "*Enter Chasecam Mode",                    PMENU_ALIGN_LEFT,    NULL, OSP_changeChase },
    { "*Change HUD Layout",                      PMENU_ALIGN_LEFT,    NULL, OSP_changeHUD },
    { "*Player ID",                              PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Help",                                   PMENU_ALIGN_LEFT,    NULL, OSP_helpMenu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t AdminMain_Menu[17] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Main Admin Menu ]",                     PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Kick Player",                            PMENU_ALIGN_LEFT,    NULL, OSP_adminSelectMenu },
    { "*Ban Player",                             PMENU_ALIGN_LEFT,    NULL, OSP_adminSelectMenu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Change Map",                             PMENU_ALIGN_LEFT,    NULL, OSP_adminSelectMenu },
    { "*Change Server Settings",                 PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Match Controls",                         PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Exit Admin Controls",                    PMENU_ALIGN_LEFT,    NULL, OSP_returnMainTeam_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t AdminSelect_Menu[17] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Map Selection Menu 000 ]",              PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Select new map to load:00",              PMENU_ALIGN_LEFT,    NULL, OSP_mapAdminSelect_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Mapname1234567890123456789",              PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Load selected map",                      PMENU_ALIGN_LEFT,    NULL, OSP_mapAdminChoose },
    { "*Return to main menu",                    PMENU_ALIGN_LEFT,    NULL, OSP_returnMainAdmin_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Vote_Menu[19] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Voting Menu ]",                         PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "Map: q2dm12345678901234",                 PMENU_ALIGN_LEFT,    NULL, OSP_changeMap_menu },
    { "Config: 1234567890123456789012345689012", PMENU_ALIGN_LEFT,    NULL, OSP_changeConfig_menu },
    { "Item toggles...",                         PMENU_ALIGN_LEFT,    NULL, OSP_voteMenu2 },
    { "Gladiator Bots...",                       PMENU_ALIGN_LEFT,    NULL, OSP_botMenu },
    { "TimeLimit: 9999",                         PMENU_ALIGN_LEFT,    NULL, OSP_changeTime_menu },
    { "FragLimit: 9999",                         PMENU_ALIGN_LEFT,    NULL, OSP_changeFrag_menu },
    { "The Hook: [DISABLED]",                    PMENU_ALIGN_LEFT,    NULL, OSP_changeHook_menu },
    { "Runes: [DISABLED]",                       PMENU_ALIGN_LEFT,    NULL, OSP_changeRunes_menu },
    { "Kick: 12345678901234567",                 PMENU_ALIGN_LEFT,    NULL, OSP_changeKick_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Propose Change",                         PMENU_ALIGN_LEFT,    NULL, OSP_proposeVote_menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, OSP_returnMainTeam_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "ENTR/BKSP selects fwd/back",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Vote_Menu2[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Item Voting Menu ]",                    PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "Allow Quad: YES",                         PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Allow Invul: YES",                        PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Quad Drop: YES",                          PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Allow BFG: YES",                          PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Allow Power Armor: YES",                  PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Weapons Stay: YES",                       PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Hurt Self: YES",                          PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { "Hurt Team: YES",                          PMENU_ALIGN_LEFT,    NULL, OSP_changeItems_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Propose Change",                         PMENU_ALIGN_LEFT,    NULL, OSP_proposeVote_menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, OSP_returnMainTeam_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "ENTR/BKSP selects fwd/back",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Bot_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Gladiator Bots Menu ]",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*Add specific bot:",                      PMENU_ALIGN_LEFT,    NULL, OSP_addSpecificBot_menu },
    { "GB|12345678901234567",                    PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Add random bots: 99",                     PMENU_ALIGN_LEFT,    NULL, OSP_addBots_menu },
    { "Remove random bots: 99",                  PMENU_ALIGN_LEFT,    NULL, OSP_removeBots_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Total active bots: 99",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Propose Change",                         PMENU_ALIGN_LEFT,    NULL, OSP_proposeVote_menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, OSP_returnMainTeam_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "ENTR/BKSP selects fwd/back",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Proposal_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Proposal Selection ]",                  PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*Proposal: ",                             PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Change map to q2dm8 blah",                PMENU_ALIGN_CENTER,  NULL, NULL },
    { "12345678901234567890123",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "50% Accepted, 50% Declined",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "51% Needed to Decide",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Accept Proposal",                        PMENU_ALIGN_LEFT,    NULL, OSP_acceptVote_menu },
    { "*Decline Proposal",                       PMENU_ALIGN_LEFT,    NULL, OSP_declineVote_menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Proposal_Menu2[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Proposal Selection ]",                  PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "Allow Quad: YESNO",                       PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Allow Invul: YESNO",                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Drop Quad: YESNO",                        PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Allow BFG: YESNO",                        PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Allow Power Armor: YESNO",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Weapons Stay: YESNO",                     PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Hurt Self: YESNO",                        PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Hurt Team: YESNO",                        PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "50% Accepted, 50% Declined",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "51% Needed to Decide",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Accept Proposal",                        PMENU_ALIGN_LEFT,    NULL, OSP_acceptVote_menu },
    { "*Decline Proposal",                       PMENU_ALIGN_LEFT,    NULL, OSP_declineVote_menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_CENTER,  NULL, NULL },
};
pmenu_t Help_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*[ Console Commands ]",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "vote: Vote on/make changes",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "yes/no: Accept/deny vote",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "hook/unhook: Uses grapple",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "chasecam: Toggle chasecam",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "observe: Toggle observer",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "id: Toggle player ID",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { "motd: Message Of The Day",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "referee: Enable ref cmds",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "stats: Show player stats",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "oldscore: Show last scores",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "oldstats: Show last stats",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Show Match Commands",                    PMENU_ALIGN_LEFT,    NULL, OSP_help2Menu },
    { "*Show Team/1v1 Commands",                 PMENU_ALIGN_LEFT,    NULL, OSP_help3Menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Help2_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*[ Match Commands ]",                     PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "ready: Switch to READY",                  PMENU_ALIGN_LEFT,    NULL, NULL },
    { "       status",                           PMENU_ALIGN_LEFT,    NULL, NULL },
    { "notready: Switch to",                     PMENU_ALIGN_LEFT,    NULL, NULL },
    { "          NOTREADY status",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "time: Call timeout/timein",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "matchinfo: Show all match",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "           parameters",                   PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Show Console Commands",                  PMENU_ALIGN_LEFT,    NULL, OSP_helpMenu },
    { "*Show Team/1v1 Commands",                 PMENU_ALIGN_LEFT,    NULL, OSP_help3Menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Help3_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*[ Team/1v1 Commands ]",                  PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "teamname: Change teamname",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "teamskin: Change teamskin",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "join: Join specified team",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "switchteam: Switch teams",                PMENU_ALIGN_LEFT,    NULL, NULL },
    { "captain: Show/set team capt",             PMENU_ALIGN_LEFT,    NULL, NULL },
    { "lockteam: Lock team",                     PMENU_ALIGN_LEFT,    NULL, NULL },
    { "unlockteam: Unlock team",                 PMENU_ALIGN_LEFT,    NULL, NULL },
    { "invite: Invite a player",                 PMENU_ALIGN_LEFT,    NULL, NULL },
    { "remove: Remove teammate",                 PMENU_ALIGN_LEFT,    NULL, NULL },
    { "joincode: View/set/use",                  PMENU_ALIGN_LEFT,    NULL, NULL },
    { "          team's joincode",               PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Show Console Commands",                  PMENU_ALIGN_LEFT,    NULL, OSP_helpMenu },
    { "*Show Match Commands",                    PMENU_ALIGN_LEFT,    NULL, OSP_help2Menu },
    { "*Return to Main Menu",                    PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
pmenu_t Invite_Menu[18] = {
    { "*OSP Tourney DeathMatch",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { "[ Invitation Menu ]",                     PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*You have been invited",                  PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*to join team:",                          PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_RIGHT,   NULL, NULL },
    { NULL,                                      PMENU_ALIGN_RIGHT,   NULL, NULL },
    { "Team_A Team_B Team_C oo",                 PMENU_ALIGN_CENTER,  NULL, NULL },
    { NULL,                                      PMENU_ALIGN_RIGHT,   NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "*Accept Invitation",                      PMENU_ALIGN_LEFT,    NULL, OSP_joinTeam_menu },
    { "*Deny Invitation",                        PMENU_ALIGN_LEFT,    NULL, OSP_inviteClose_menu },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { NULL,                                      PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Use [ and ] to move cursor",              PMENU_ALIGN_LEFT,    NULL, NULL },
    { "Press ENTER to select",                   PMENU_ALIGN_CENTER,  NULL, NULL },
    { "*v(2.75)",                                PMENU_ALIGN_RIGHT,   NULL, NULL },
};
char    voted_botname[32];

// The menu text the OSP_update*Menu functions build.  Every *_Menu table
// entry's `text` is just a pointer, so each builder sprintfs into 32-byte
// buffers of its own and points the entries at them.
//
// The buffers are FUNCTION-LOCAL statics, and their names matter.  VC6 orders
// uninitialised statics by a hash of the decorated name, so the order in real's
// DLL is evidence for the spelling:
//   - <item>val for a line of text and <item>idx for the int its entry's `arg`
//     points at (mapval, quadval, quadidx, ...) is a RECOVERED scheme.  Its 37
//     names, in the two vote builders, the second proposal builder and the bot
//     builder, all fall in real's order.  As file-scope statics the same names
//     do no better than chance, which is what puts them inside the functions.
//   - The other names are <INVENTED>: they say what the line holds AND hash to
//     the place real gives it.
// Renaming any of them moves the DLL's .bss.  The ELF does not see the names; it
// pins the declaration ORDER, one block per builder with the ints first.

// <INVENTED NAMES>: the three ints the AdminMain_Menu select entries carry,
// dereferenced into resp.osp_r238.
static int  admin_mode_map = 1;
static int  admin_mode_ban = 2;
static int  admin_mode_kick = 4;

/*
================
OSP_refereeOnly

THE MENU ROUTE INTO THE ADMIN TREE HAS NO CHECK OF ITS OWN.

The text route does: osp_clientcmd.c gates `r_kick`, `r_ban`, `r_map` and the
rest behind `else if (ent->osp_e39c)`, so a player who types one is refused by
the dispatcher before the command function is reached -- which is why
OSP_rban_cmd and friends never needed a check inside them.  The menu route
reaches the SAME functions and was gated by one thing only: whether
OSP_updateTeamMenu/OSP_updateDMMenu had left a SelectFunc on the "*Admin Menu"
row.  That is a field in a file-scope table, written from THIS client's
`osp_e39c` and read by every client -- so before p_menu.c's per-client copy, a
referee opening their menu handed the row to anyone else who had one open and
then moved the cursor.

The copy closes the reachable path; this closes the CLASS.  A row's SelectFunc
is a drawing decision.  It is not an authorisation, and nothing below it should
have been treating it as one.  Six entry points ask here: the two that open an
admin menu, the two that move its selection, and the two that act.

Truthy, not `== 1`, because that is what the flag means: 1 is a referee who came
in through the match's ref_passwd and 2 is one who used `referee` with
referee_password or rcon.  Both are referees, both are what osp_clientcmd.c's
dispatcher accepts, and both are what the menu row itself tests -- so this adds
no new policy, it applies the existing one where it was missing.
================
*/
static bool OSP_refereeOnly(edict_t *ent)
{
    if (ent->osp_e39c)
        return true;

    gi.cprintf(ent, PRINT_HIGH, "You are not a referee.\n");
    return false;
}

// gamex86.dll: 100309E0..10030A2B
// gamei386.so: 0005DAFC..0005DB40
void OSP_teamMenu(edict_t *ent)
{
    int     cur;

    if (ent->client->inmenu)
        PMenu_Close(ent);
    else {
        cur = OSP_updateTeamMenu(ent);
        PMenu_Open(ent, Team_Menu, cur, 18);
    }
}

// gamex86.dll: 10030A2B..10030A76
// gamei386.so: 0005DB40..0005DB84
void OSP_DMMenu(edict_t *ent)
{
    int     cur;

    if (ent->client->inmenu)
        PMenu_Close(ent);
    else {
        cur = OSP_updateDMMenu(ent);
        PMenu_Open(ent, RegDM_Menu, cur, 18);
    }
}

// gamex86.dll: 10030A76..10030AC1
// gamei386.so: 0005DB84..0005DBC8
void OSP_adminMenu(edict_t *ent)
{
    int     cur;

    // Before the toggle, not inside it: a non-referee has no admin menu to
    // close, and `inven` closes whatever is open anyway.
    if (!OSP_refereeOnly(ent))
        return;

    if (ent->client->inmenu)
        PMenu_Close(ent);
    else {
        cur = OSP_updateAdminMenu(ent);
        PMenu_Open(ent, AdminMain_Menu, cur, 17);
    }
}

// gamex86.dll: 10030AC1..10030B17
// gamei386.so: 0005DBC8..0005DC1F
void OSP_adminSelectMenu(edict_t *ent, pmenu_t *p)
{
    int     which;

    if (!OSP_refereeOnly(ent))
        return;

    // READ THE ARG BEFORE THE CLOSE.  `p` points into this client's private
    // copy of the rows, and PMenu_Close() frees that copy -- so the original's
    // order, close and then dereference, became a read of released memory the
    // moment the entries stopped being the global table (p_menu.c departure
    // 2).  It is the only leaf that does this: the other two `*(int *)p->arg`
    // sites, OSP_joinTeam_menu and OSP_changeItems_menu, read before they
    // close anything.
    which = *(int *)p->arg;

    PMenu_Close(ent);
    ent->client->resp.osp_r238 = which;
    ent->client->resp.osp_r290 = -1;
    OSP_updateAdminSelectMenu(ent);
    PMenu_Open(ent, AdminSelect_Menu, 6, 17);
}

// The voting menu opener. An observer may not open it while there are humans
// playing -- `active_clients - botglobals.numbots` is "somebody other than a
// bot is in the game". Once a vote is running the menu becomes read-only: the
// Proposal menu shows what is on the table, and vote_item 0x20 (the item
// toggles) gets its own wider variant.
// gamex86.dll: 10030B17..10030CBF
// gamei386.so: 0005DC20..0005DDD2
void OSP_voteMenu(edict_t *ent, pmenu_t *p)
{
    if (m_mode && active_clients - botglobals.numbots && !ent->osp_e39c &&
        ent->client->resp.entered != ENTERED_ENTERED) {
        gi.cprintf(ent, PRINT_HIGH, "Observers cannot vote with active\n");
        gi.cprintf(ent, PRINT_HIGH, "players in the game.\n");
        return;
    }

    PMenu_Close(ent);

    if (!vote_inprogress) {
        // Seed the staging copy of everything that can be voted on with what
        // is in force now, so the menu opens showing no pending change.
        ent->client->resp.osp_r254 = 0;
        ent->client->resp.osp_r290 = -1;
        ent->client->resp.osp_r258 = -1;
        ent->client->resp.osp_r2a0 = (int)timelimit->value;
        ent->client->resp.osp_r25c = (int)fraglimit->value;
        ent->client->resp.osp_r298 = rune_stat;
        ent->client->resp.osp_r268 = -1;
        if ((int)hook_enable->value)
            ent->client->resp.osp_r260 = 1;
        else
            ent->client->resp.osp_r260 = 0;

        OSP_updateVoteMenu(ent);
        PMenu_Open(ent, Vote_Menu, 0, 19);
    } else if (vote_item != 0x20) {
        OSP_updateProposalMenu(ent);
        PMenu_Open(ent, Proposal_Menu, 0, 18);
    } else {
        OSP_updateProposalMenu2(ent);
        PMenu_Open(ent, Proposal_Menu2, 0, 18);
    }
}

// gamex86.dll: 10030CBF..10030D53
// gamei386.so: 0005DDD4..0005DE61
void OSP_voteMenu2(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, you can change only one item at a time!\n");
        return;
    }

    PMenu_Close(ent);
    if (!vote_inprogress) {
        ent->client->resp.osp_r2a4 = item_settings;
        OSP_updateVoteMenu2(ent);
        PMenu_Open(ent, Vote_Menu2, 0, 18);
    } else {
        OSP_updateProposalMenu(ent);
        PMenu_Open(ent, Proposal_Menu, 0, 18);
    }
}

// gamex86.dll: 10030D53..10030E0E
// gamei386.so: 0005DE64..0005DF0D
void OSP_botMenu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    PMenu_Close(ent);

    if (!vote_inprogress) {
        ent->client->resp.osp_r29c = -1;
        ent->client->resp.osp_r250 = 0;
        ent->client->resp.osp_r294 = 0;
        CheckForNewBotFile();
        OSP_updateBotMenu(ent);
        PMenu_Open(ent, Bot_Menu, 0, 18);
    } else {
        OSP_updateProposalMenu(ent);
        PMenu_Open(ent, Proposal_Menu, 0, 18);
    }
}

// gamex86.dll: 10030E0E..10030E53
// gamei386.so: 0005DF10..0005DF71
void OSP_helpMenu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    if (m_mode < 2)
        Help_Menu[16].SelectFunc = OSP_returnMainDM_menu;
    else
        Help_Menu[16].SelectFunc = OSP_returnMainTeam_menu;
    PMenu_Open(ent, Help_Menu, 2, 18);
}

// gamex86.dll: 10030E53..10030E98
// gamei386.so: 0005DF74..0005DFD5
void OSP_help2Menu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    if (m_mode < 2)
        Help2_Menu[16].SelectFunc = OSP_returnMainDM_menu;
    else
        Help2_Menu[16].SelectFunc = OSP_returnMainTeam_menu;
    PMenu_Open(ent, Help2_Menu, 2, 18);
}

// gamex86.dll: 10030E98..10030EDD
// gamei386.so: 0005DFD8..0005E039
void OSP_help3Menu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    if (m_mode < 2)
        Help3_Menu[16].SelectFunc = OSP_returnMainDM_menu;
    else
        Help3_Menu[16].SelectFunc = OSP_returnMainTeam_menu;
    PMenu_Open(ent, Help3_Menu, 2, 18);
}

// gamex86.dll: 10030EDD..10030F26
// gamei386.so: 0005E03C..0005E081
void OSP_inviteMenu(edict_t *ent)
{
    int     cur;

    if (ent->client->inmenu)
        PMenu_Close(ent);
    cur = OSP_updateInviteMenu(ent);
    PMenu_Open(ent, Invite_Menu, cur, 18);
}

// Rebuild the team-mode main menu and return where the cursor should sit.
// `pick` is an EMPTY team the client could found: if they carry a default team
// name (team mode) or in 1v1, that slot's "*Join" line is relabelled with the
// name they would create rather than the team's current one. A team whose name
// already matches cancels the offer, which is what the shared `pick = -1`
// break at the bottom of the search loop does.
// gamex86.dll: 10030F26..100314B2
// gamei386.so: 0005E084..0005E609
int OSP_updateTeamMenu(edict_t *ent)
{
    static int  teamAindex;
    static int  teamBindex;
    static char titleval[32];
    static char teamName[2][32];
    static char teamAplayers[32];
    static char teamBplayers[32];
    static char admin_menu[32];
    static char observe_mode[32];
    static char chasecam_mode[32];
    static char ngstats_mode[32];
    static char client_id[32];
    static char allow_vote[32];
    char    duelname[16];       // what a 1v1 slot is called with ent in it
    int     i;
    int     pick;

    Q_strlcpy(duelname, ent->client->pers.netname, sizeof(duelname));
    OSP_stripStuffChars(duelname);

    pick = -1;
    Q_snprintf(teamName[0], sizeof(teamName[0]), "*Join %s", teams[0].netname);
    Q_snprintf(teamName[1], sizeof(teamName[1]), "*Join %s", teams[1].netname);
    Q_snprintf(teamAplayers, sizeof(teamAplayers), "*(%d players)", OSP_teamCount(0));
    Q_snprintf(teamBplayers, sizeof(teamBplayers), "*(%d players)", OSP_teamCount(1));

    if (m_mode == 2)
        Q_snprintf(titleval, sizeof(titleval), "[ Teamplay Mode ]");
    else
        Q_snprintf(titleval, sizeof(titleval), "[ 1v1 Mode ]");

    for (i = 1; i >= 0; i--) {
        if (!OSP_teamCount(i))
            pick = i;

        if (ent->osp_e3a0[0] && m_mode == 2 &&
            !Q_stricmp(teams[i].netname, ent->osp_e3a0)) {
            pick = -1;
            break;
        }
        if (m_mode == 3 && !Q_stricmp(teams[i].netname, duelname)) {
            pick = -1;
            break;
        }
    }

    if (pick >= 0 && m_mode == 2 && ent->osp_e3a0[0])
        Q_snprintf(teamName[pick], sizeof(teamName[pick]), "*Join %s", ent->osp_e3a0);
    else if (pick >= 0 && m_mode == 3)
        Q_snprintf(teamName[pick], sizeof(teamName[pick]), "*Join %s", duelname);

    Team_Menu[1].text = titleval;
    Team_Menu[3].text = teamName[0];
    Team_Menu[4].text = teamAplayers;
    Team_Menu[5].text = teamName[1];
    Team_Menu[6].text = teamBplayers;

    teamAindex = 0;
    teamBindex = 1;
    Team_Menu[3].arg = &teamAindex;
    Team_Menu[5].arg = &teamBindex;

    if (ent->osp_e39c) {
        Q_snprintf(admin_menu, sizeof(admin_menu), "*Admin Menu");
        Team_Menu[7].SelectFunc = OSP_returnMainAdmin_menu;
    } else {
        Q_snprintf(admin_menu, sizeof(admin_menu), " ");
        Team_Menu[7].SelectFunc = NULL;
    }
    Team_Menu[7].text = admin_menu;

    if (ent->client->resp.entered != 2)
        Q_snprintf(observe_mode, sizeof(observe_mode), "*Enter OBSERVER Mode");
    else
        Q_snprintf(observe_mode, sizeof(observe_mode), "*Leave OBSERVER Mode");
    Team_Menu[9].text = observe_mode;

    if (ent->client->resp.entered != 4 && ent->client->resp.entered != 8)
        Q_snprintf(chasecam_mode, sizeof(chasecam_mode), "*Enter CHASECAM Mode");
    else
        Q_snprintf(chasecam_mode, sizeof(chasecam_mode), "*Leave CHASECAM Mode");
    Team_Menu[10].text = chasecam_mode;

    if ((int)allow_id->value == 2) {
        Q_snprintf(client_id, sizeof(client_id), "*Player ID: OFF [LOCKED]");
        Team_Menu[11].SelectFunc = NULL;
    } else if ((int)allow_id->value == 3) {
        Q_snprintf(client_id, sizeof(client_id), "*Player ID: ON [LOCKED]");
        Team_Menu[11].SelectFunc = NULL;
    } else {
        Team_Menu[11].SelectFunc = OSP_toggleID_menu;
        if (ent->client->resp.osp_r204)
            Q_snprintf(client_id, sizeof(client_id), "*Player ID: ON");
        else
            Q_snprintf(client_id, sizeof(client_id), "*Player ID: OFF");
    }
    Team_Menu[11].text = client_id;

    Q_strlcpy(ngstats_mode, "*Change HUD Layout", sizeof(ngstats_mode));
    Team_Menu[12].text = ngstats_mode;
    Team_Menu[12].SelectFunc = OSP_changeHUD;

    if (!(int)vote_enable->value) {
        Q_snprintf(allow_vote, sizeof(allow_vote), "*Voting Menu [DISABLED]");
        Team_Menu[8].text = allow_vote;
        Team_Menu[8].SelectFunc = NULL;
    } else {
        Q_snprintf(allow_vote, sizeof(allow_vote), "*Voting Menu");
        Team_Menu[8].text = allow_vote;
        Team_Menu[8].SelectFunc = OSP_voteMenu;
    }

    if (ent->osp_e39c) {
        if (sync_stat > 2 || ent->client->resp.entered == ENTERED_ENTERED)
            return 7;
    }

    if (ent->client->resp.entered == ENTERED_ENTERED ||
        (vote_inprogress && !ent->client->resp.osp_r2d8) ||
        (m_mode == 3 && OSP_teamCount(0) && OSP_teamCount(1)))
        return 8;

    if (pick >= 0)
        return pick * 2 + 3;

    // Neither team is empty: sit on the smaller one, and toss a coin on a tie.
    if (OSP_teamCount(0) > OSP_teamCount(1))
        return 5;
    if (OSP_teamCount(1) > OSP_teamCount(0))
        return 3;

    return (Q_rand() & 1) ? 3 : 5;
}

// gamex86.dll: 100314B2..100314CF
// gamei386.so: 0005E60C..0005E65C
void OSP_returnMainTeam_menu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    OSP_teamMenu(ent);
}

// gamex86.dll: 100314CF..1003151E
// gamei386.so: 0005E65C..0005E6B0
void OSP_toggleID_menu(edict_t *ent, pmenu_t *p)
{
    OSP_id_cmd(ent);
    if (m_mode > 1) {
        OSP_updateTeamMenu(ent);
        PMenu_Sync(ent, Team_Menu);
    } else {
        OSP_updateDMMenu(ent);
        PMenu_Sync(ent, RegDM_Menu);
    }
    PMenu_Update(ent);
}

// gamex86.dll: 1003151E..1003152F
// gamei386.so: 0005E6B0..0005E6CD
void OSP_changeHUD(edict_t *ent, pmenu_t *p)
{
    OSP_hud_cmd(ent);
}

// gamex86.dll: 10031578..100315A5
// gamei386.so: 0005E730..0005E764
void OSP_changeObserve(edict_t *ent, pmenu_t *p)
{
    OSP_startObserve(ent);
    PMenu_Close(ent);
    ent->client->resp.osp_r24c = 2;
}

// gamex86.dll: 100315A5..10031618
// gamei386.so: 0005E764..0005E7D8
void OSP_changeChase(edict_t *ent, pmenu_t *p)
{
    if ((!active_clients && ent->client->resp.entered == 2) ||
        (active_clients == 1 && ent->client->resp.entered == 1)) {
        gi.cprintf(ent, PRINT_HIGH, "No clients to chase.\n");
        return;
    }

    OSP_ChaseCam(ent);
    ent->client->resp.osp_r24c = 2;
    PMenu_Close(ent);
}

// Rebuild the plain-DM main menu for one client and return where the cursor
// should sit. Every visible line is a static buffer this fills in; an entry is
// greyed out by nulling its SelectFunc rather than by hiding it.
// "*Join <team>" from the team menu. `p->arg` is the team index. resp.osp_r078
// is the pending invitation (team + 1), which is what gets a client past a
// locked or full team; resp.osp_r030 is "has been in the game before", so a
// first-time joiner can still found an empty team from their default name.
// gamex86.dll: 10031618..10031B46
// gamei386.so: 0005E7D8..0005ED13
void OSP_joinTeam_menu(edict_t *ent, pmenu_t *p)
{
    int     tnum;
    int     pick;
    int     invited;
    int     i;

    tnum = *(int *)p->arg;
    invited = ent->client->resp.osp_r078;

    if (ent->client->resp.team == tnum) {
        gi.cprintf(ent, PRINT_HIGH, "You are already on \"%s\"!\n",
                   teams[tnum].netname);
        return;
    }

    if (OSP_refuseReferee(ent)) {
        PMenu_Close(ent);
        return;
    }

    if (who_paused == -2) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, cannot join during a forced pause.\n");
        return;
    }

    if (sync_stat == 4 && !invited && (int)match_latejoin->value <= 1) {
        gi.cprintf(ent, PRINT_HIGH, "Match in progress. You can only observe.\n");
        PMenu_Close(ent);
        return;
    }

    if (m_mode == 3 && !OSP_1v1AllowJoin(ent)) {
        PMenu_Close(ent);
        return;
    }

    for (i = 1, pick = -2; i >= 0; i--) {
        if (!OSP_teamCount(i))
            pick = i;
        if (ent->osp_e3a0[0] && m_mode == 2 &&
            !Q_stricmp(teams[i].netname, ent->osp_e3a0)) {
            pick = -1;
            break;
        }
    }

    if (!ent->client->resp.osp_r030 && m_mode == 2 &&
        !OSP_isLockedOut(ent, tnum) && pick == tnum) {
        if (OSP_defaultTeam(ent))
            goto joined;
    }

    if (m_mode == 3 && OSP_1v1Team(ent))
        goto joined;

    if ((!(OSP_teamCount(tnum) >= (int)team_maxplayers->value && !invited)
         || (m_mode == 2 && ((int)match_latejoin->value > 2
                             || (sync_stat > 2 && (int)match_latejoin->value == 2 &&
                                 OSP_teamCount(tnum) < (int)team_maxplayers->value))))
        && !OSP_isLockedOut(ent, tnum)) {
        if (invited) {
            if (tnum != invited - 1 &&
                OSP_teamCount(tnum) >= (int)team_maxplayers->value) {
                gi.cprintf(ent, PRINT_HIGH,
                           "You've been invited to join only team %s\n",
                           teams[invited - 1].greenname);
                return;
            }
            ent->client->resp.osp_r078 = 0;
        }

        if (!OSP_addTeamMember(ent, tnum))
            return;
        goto joined;
    } else {
        if (OSP_isLockedOut(ent, tnum))
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" is locked.\n", teams[tnum].netname);
        else
            gi.cprintf(ent, PRINT_HIGH, "\"%s\" is full.\n", teams[tnum].netname);
        return;
    }

joined:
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
            OSP_setSingleAccuracy(ent);
        } else
            ent->client->resp.enterframe =
                level.framenum - ent->client->resp.osp_r2d4;

        gi.bprintf(PRINT_HIGH, "%s entered the game (clients = %i)\n",
                   ent->client->pers.netname, active_clients);
        EntityListAdd(ent);
        OSP_Stats_PlayerEnter(ent);
    }

    ent->client->resp.score = ent->client->resp.osp_r248;
    ent->client->resp.osp_r0a0--;
    ent->client->resp.osp_r010 -= 2;
    OSP_notready_cmd(ent, true);

    if (sync_stat > 2)
        OSP_initTeamFrags(ent);
    OSP_setShowParams();
    PMenu_Close(ent);
}

// gamex86.dll: 10031B46..10031E6E
// gamei386.so: 0005ED14..0005F049
int OSP_updateDMMenu(edict_t *ent)
{
    static char play_item[32];
    static char admin_menu[32];
    static char client_id[32];
    static char allow_vote[32];
    static char observe_mode[32];
    static char chasecam_mode[32];
    static char ngstats_mode[32];

    if (ent->client->resp.entered == ENTERED_ENTERED)
        Q_snprintf(play_item, sizeof(play_item), "*Return to Play");
    else
        Q_snprintf(play_item, sizeof(play_item), "*Enter the Game");
    RegDM_Menu[4].text = play_item;

    // THE `else` IS NOT COSMETIC.  These tables are file-scope globals and the
    // builders restage them per client, so a branch that only ever CLEARS a
    // SelectFunc is a one-way latch.  `RegDM_Menu[4]` -- "Enter the Game" -- is
    // assigned nowhere else in the mod, so its only non-NULL value is the
    // initialiser.  One referee opening the DM menu, or anyone opening it
    // during a match with late joining locked, killed that row for EVERY
    // client; and because the table has static storage duration and nothing
    // re-initialises it, the row stayed dead across map changes for the life of
    // the loaded library.  Copying the rows per client (p_menu.c departure 2)
    // does not reach this: what is latched is the template every copy is taken
    // from.
    if (ent->osp_e39c == 1 ||
        (sync_stat == 4 && (int)match_latejoin->value <= 1))
        RegDM_Menu[4].SelectFunc = NULL;
    else
        RegDM_Menu[4].SelectFunc = OSP_dmReturn_menu;

    if (ent->osp_e39c) {
        Q_snprintf(admin_menu, sizeof(admin_menu), "*Admin Menu");
        RegDM_Menu[6].SelectFunc = OSP_returnMainAdmin_menu;
    } else {
        Q_snprintf(admin_menu, sizeof(admin_menu), " ");
        RegDM_Menu[6].SelectFunc = NULL;
    }
    RegDM_Menu[6].text = admin_menu;

    if (ent->client->resp.entered != 2)
        Q_snprintf(observe_mode, sizeof(observe_mode), "*Enter OBSERVER Mode");
    else
        Q_snprintf(observe_mode, sizeof(observe_mode), "*Leave OBSERVER Mode");
    RegDM_Menu[7].text = observe_mode;

    if (ent->client->resp.entered != 4 &&
        ent->client->resp.entered != 8)
        Q_snprintf(chasecam_mode, sizeof(chasecam_mode), "*Enter CHASECAM Mode");
    else
        Q_snprintf(chasecam_mode, sizeof(chasecam_mode), "*Leave CHASECAM Mode");
    RegDM_Menu[8].text = chasecam_mode;

    // allow_id 2 and 3 are the server-locked off/on settings, so the line
    // still shows the state but cannot be selected.
    if ((int)allow_id->value == 2) {
        Q_snprintf(client_id, sizeof(client_id), "*Player ID: OFF [LOCKED]");
        RegDM_Menu[10].SelectFunc = NULL;
    } else if ((int)allow_id->value == 3) {
        Q_snprintf(client_id, sizeof(client_id), "*Player ID: ON [LOCKED]");
        RegDM_Menu[10].SelectFunc = NULL;
    } else {
        RegDM_Menu[10].SelectFunc = OSP_toggleID_menu;
        if (ent->client->resp.osp_r204)
            Q_snprintf(client_id, sizeof(client_id), "*Player ID: ON");
        else
            Q_snprintf(client_id, sizeof(client_id), "*Player ID: OFF");
    }
    RegDM_Menu[10].text = client_id;

    if (!(int)vote_enable->value) {
        Q_snprintf(allow_vote, sizeof(allow_vote), "*Voting Menu [DISABLED]");
        RegDM_Menu[5].text = allow_vote;
        RegDM_Menu[5].SelectFunc = NULL;
    } else {
        Q_snprintf(allow_vote, sizeof(allow_vote), "*Voting Menu");
        RegDM_Menu[5].text = allow_vote;
        RegDM_Menu[5].SelectFunc = OSP_voteMenu;
    }

    Q_strlcpy(ngstats_mode, "*Change HUD Layout", sizeof(ngstats_mode));
    RegDM_Menu[9].text = ngstats_mode;
    RegDM_Menu[9].SelectFunc = OSP_changeHUD;

    OSP_setShowParams();

    // Park the cursor on the vote line while a vote this client has not
    // answered yet is running.
    if (vote_inprogress && !ent->client->resp.osp_r2d8)
        return 5;
    if (ent->osp_e39c)
        return 6;
    return 4;
}

// gamex86.dll: 10031E6E..10031E8B
// gamei386.so: 0005F04C..0005F09C
void OSP_returnMainDM_menu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    OSP_DMMenu(ent);
}

// "*Return to Play" / "*Enter the Game" from the DM menu. Everything from
// `active_clients++` down is the same join sequence osp_teams.c's
// OSP_teamjoin_cmd runs; the difference is that a first-time entrant also gets
// its accuracy slot seeded, where a re-entrant keeps its old enterframe.
// gamex86.dll: 10031E8B..1003205F
// gamei386.so: 0005F09C..0005F226
void OSP_dmReturn_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.entered != ENTERED_ENTERED) {
        if (OSP_refuseReferee(ent))
            return;

        if (sync_stat == 4 && (int)match_latejoin->value <= 1) {
            gi.cprintf(ent, PRINT_HIGH,
                       "Sorry, you cannot enter a match in progress\n");
            return;
        }

        active_clients++;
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
            ent->client->resp.enterframe =
                level.framenum - ent->client->resp.osp_r2d4;

        if (sync_stat < 4) {
            ent->client->resp.osp_r010 -= 2;
            OSP_notready_cmd(ent, true);
        }

        gi.bprintf(PRINT_HIGH, "%s entered the game (clients = %i)\n",
                   ent->client->pers.netname, active_clients);

        ent->client->resp.score = ent->client->resp.osp_r248;
        ent->client->resp.osp_r0a0--;
        ent->client->resp.osp_r09c--;
        EntityListAdd(ent);
        OSP_DoRankSort();
        OSP_Stats_PlayerEnter(ent);
    }

    PMenu_Close(ent);
}

// The item-toggle voting page. resp.osp_r2a4 is the staged copy of
// `item_settings`, one bit per line, and each menu entry's `arg` is a static
// int holding that line's bit -- which is what OSP_changeItems_menu XORs in.
// Rebuild the voting menu. Each of the nine votable things has its own
// `vote_enable_*` cvar: zero shows "[LOCKED]" and nulls the entry's
// SelectFunc, otherwise the line shows the client's STAGED value (the
// resp.osp_r2xx copy the leaves cycle), not what is in force.
// gamex86.dll: 1003205F..100325CB
// gamei386.so: 0005F228..0005F8B5
void OSP_updateVoteMenu(edict_t *ent)
{
    static char mapval[32];
    static char confval[32];
    static char togglesval[32];
    static char botsval[32];
    static char timeval[32];
    static char fragval[32];
    static char hookval[32];
    static char runesval[32];
    static char kickval[32];

    if (!(int)vote_enable_map->value) {
        Q_snprintf(mapval, sizeof(mapval), "Map: [LOCKED]");
        Vote_Menu[3].SelectFunc = NULL;
    } else if (!map_size) {
        Q_snprintf(mapval, sizeof(mapval), "Map: [NOT AVAILABLE]");
        Vote_Menu[3].SelectFunc = NULL;
    } else if (ent->client->resp.osp_r290 == -1) {
        Q_snprintf(mapval, sizeof(mapval), "Map: [SELECT]");
        Vote_Menu[3].SelectFunc = OSP_changeMap_menu;
    } else {
        Q_snprintf(mapval, sizeof(mapval), "Map: %s",
                   ent->client->resp.osp_r290 < map_size ?
                   map[ent->client->resp.osp_r290].name : "?");
        Vote_Menu[3].SelectFunc = OSP_changeMap_menu;
    }

    if (!(int)vote_enable_config->value) {
        Q_snprintf(confval, sizeof(confval), "Config: [LOCKED]");
        Vote_Menu[4].SelectFunc = NULL;
    } else if (!conf_size) {
        Q_snprintf(confval, sizeof(confval), "Config: [NOT AVAILABLE]");
        Vote_Menu[4].SelectFunc = NULL;
    } else if (ent->client->resp.osp_r258 == -1) {
        Q_snprintf(confval, sizeof(confval), "Config: [SELECT]");
        Vote_Menu[4].SelectFunc = OSP_changeConfig_menu;
    } else {
        // The description if the config has one, otherwise its filename, and
        // either way clipped to 22 characters so the line still fits.
        char cfg[24];

        if (ent->client->resp.osp_r258 >= conf_size)
            Q_strlcpy(cfg, "?", sizeof(cfg));
        else if (conf_info[ent->client->resp.osp_r258][0])
            Q_strlcpy(cfg, conf_info[ent->client->resp.osp_r258], 23);
        else
            Q_strlcpy(cfg, conf_name[ent->client->resp.osp_r258], 23);
        Q_snprintf(confval, sizeof(confval), "Config: %s", cfg);
        Vote_Menu[4].SelectFunc = OSP_changeConfig_menu;
    }

    if (!(int)vote_enable_toggles->value) {
        Q_snprintf(togglesval, sizeof(togglesval), "Item toggles [LOCKED]");
        Vote_Menu[5].SelectFunc = NULL;
    } else {
        Q_snprintf(togglesval, sizeof(togglesval), "Item toggles...");
        Vote_Menu[5].SelectFunc = OSP_voteMenu2;
    }

    if (!(int)vote_enable_bots->value) {
        Q_snprintf(botsval, sizeof(botsval), "Gladiator Bots [LOCKED]");
        Vote_Menu[6].SelectFunc = NULL;
    } else {
        Q_snprintf(botsval, sizeof(botsval), "Gladiator Bots...");
        Vote_Menu[6].SelectFunc = OSP_botMenu;
    }

    if (!(int)vote_enable_time->value) {
        Q_snprintf(timeval, sizeof(timeval), "Timelimit: [LOCKED]");
        Vote_Menu[7].SelectFunc = NULL;
    } else if (!ent->client->resp.osp_r2a0) {
        Q_snprintf(timeval, sizeof(timeval), "Timelimit: OFF");
        Vote_Menu[7].SelectFunc = OSP_changeTime_menu;
    } else {
        Q_snprintf(timeval, sizeof(timeval), "Timelimit: %d", ent->client->resp.osp_r2a0);
        Vote_Menu[7].SelectFunc = OSP_changeTime_menu;
    }

    if (!(int)vote_enable_frag->value) {
        Q_snprintf(fragval, sizeof(fragval), "Fraglimit: [LOCKED]");
        Vote_Menu[8].SelectFunc = NULL;
    } else if (!ent->client->resp.osp_r25c) {
        Q_snprintf(fragval, sizeof(fragval), "Fraglimit: NONE");
        Vote_Menu[8].SelectFunc = OSP_changeFrag_menu;
    } else {
        Q_snprintf(fragval, sizeof(fragval), "Fraglimit: %d", ent->client->resp.osp_r25c);
        Vote_Menu[8].SelectFunc = OSP_changeFrag_menu;
    }

    if (!(int)vote_enable_hook->value) {
        Q_snprintf(hookval, sizeof(hookval), "The Hook: [LOCKED]");
        Vote_Menu[9].SelectFunc = NULL;
    } else if (!ent->client->resp.osp_r260) {
        Q_snprintf(hookval, sizeof(hookval), "The Hook: DISABLED");
        Vote_Menu[9].SelectFunc = OSP_changeHook_menu;
    } else {
        Q_snprintf(hookval, sizeof(hookval), "The Hook: ENABLED");
        Vote_Menu[9].SelectFunc = OSP_changeHook_menu;
    }

    if (!(int)vote_enable_runes->value) {
        Q_snprintf(runesval, sizeof(runesval), "Runes: [LOCKED]");
        Vote_Menu[10].SelectFunc = NULL;
    } else if (!ent->client->resp.osp_r298) {
        Q_snprintf(runesval, sizeof(runesval), "Runes: DISABLED");
        Vote_Menu[10].SelectFunc = OSP_changeRunes_menu;
    } else {
        Q_snprintf(runesval, sizeof(runesval), "Runes: ENABLED");
        Vote_Menu[10].SelectFunc = OSP_changeRunes_menu;
    }

    if (!(int)vote_enable_kick->value) {
        Q_snprintf(kickval, sizeof(kickval), "Kick: [LOCKED]");
        Vote_Menu[11].SelectFunc = NULL;
    } else if (ent->client->resp.osp_r268 == -1) {
        Q_snprintf(kickval, sizeof(kickval), "Kick: [SELECT]");
        Vote_Menu[11].SelectFunc = OSP_changeKick_menu;
    } else {
        Q_snprintf(kickval, sizeof(kickval), "Kick: %s",
                (char *)&ent->client->resp.osp_r26c[1]);
        Vote_Menu[11].SelectFunc = OSP_changeKick_menu;
    }

    Vote_Menu[3].text = mapval;
    Vote_Menu[4].text = confval;
    Vote_Menu[5].text = togglesval;
    Vote_Menu[6].text = botsval;
    Vote_Menu[7].text = timeval;
    Vote_Menu[8].text = fragval;
    Vote_Menu[9].text = hookval;
    Vote_Menu[10].text = runesval;
    Vote_Menu[11].text = kickval;

    if (m_mode > 1)
        Vote_Menu[14].SelectFunc = OSP_returnMainTeam_menu;
    else
        Vote_Menu[14].SelectFunc = OSP_returnMainDM_menu;
}

// gamex86.dll: 100325CB..100328C6
// gamei386.so: 0005F8B8..0005FBF6
void OSP_updateVoteMenu2(edict_t *ent)
{
    static int  quadidx;
    static int  invulidx;
    static int  qdropidx;
    static int  bfgidx;
    static int  parmoridx;
    static int  wstayidx;
    static int  hselfidx;
    static int  hteamidx;
    static char quadval[32];
    static char invulval[32];
    static char qdropval[32];
    static char bfgval[32];
    static char parmorval[32];
    static char wstayval[32];
    static char hselfval[32];
    static char hteamval[32];

    {
        if (ent->client->resp.osp_r2a4 & 1)
            Q_snprintf(quadval, sizeof(quadval), "Allow Quad: YES");
        else
            Q_snprintf(quadval, sizeof(quadval), "Allow Quad: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 2)
            Q_snprintf(invulval, sizeof(invulval), "Allow Invul: YES");
        else
            Q_snprintf(invulval, sizeof(invulval), "Allow Invul: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 4)
            Q_snprintf(qdropval, sizeof(qdropval), "Drop Quad: YES");
        else
            Q_snprintf(qdropval, sizeof(qdropval), "Drop Quad: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 8)
            Q_snprintf(bfgval, sizeof(bfgval), "Allow BFG: YES");
        else
            Q_snprintf(bfgval, sizeof(bfgval), "Allow BFG: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 0x10)
            Q_snprintf(parmorval, sizeof(parmorval), "Allow Power Armor: YES");
        else
            Q_snprintf(parmorval, sizeof(parmorval), "Allow Power Armor: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 0x20)
            Q_snprintf(wstayval, sizeof(wstayval), "Weapons Stay: YES");
        else
            Q_snprintf(wstayval, sizeof(wstayval), "Weapons Stay: NO");
    }

    {
        if (ent->client->resp.osp_r2a4 & 0x40)
            Q_snprintf(hselfval, sizeof(hselfval), "Hurt Self: YES");
        else
            Q_snprintf(hselfval, sizeof(hselfval), "Hurt Self: NO");
    }

    // The second one-way latch, and the same reasoning as RegDM_Menu[4] in
    // OSP_updateDMMenu: "Hurt Team" is blanked outside team play and never put
    // back, so a DM map followed by a team map left the row drawn -- its text
    // IS restaged below -- but dead, for the life of the loaded library.  The
    // restore has to be explicit because the table is a global, not because of
    // anything this client did.
    if (m_mode > 1) {
        if (ent->client->resp.osp_r2a4 & 0x80)
            Q_snprintf(hteamval, sizeof(hteamval), "Hurt Team: YES");
        else
            Q_snprintf(hteamval, sizeof(hteamval), "Hurt Team: NO");
        Vote_Menu2[10].SelectFunc = OSP_changeItems_menu;
    } else {
        hteamval[0] = 0;
        Vote_Menu2[10].SelectFunc = NULL;
    }

    quadidx = 1;
    invulidx = 2;
    qdropidx = 4;
    bfgidx = 8;
    parmoridx = 0x10;
    wstayidx = 0x20;
    hselfidx = 0x40;
    hteamidx = 0x80;

    Vote_Menu2[3].arg = &quadidx;
    Vote_Menu2[4].arg = &invulidx;
    Vote_Menu2[5].arg = &qdropidx;
    Vote_Menu2[6].arg = &bfgidx;
    Vote_Menu2[7].arg = &parmoridx;
    Vote_Menu2[8].arg = &wstayidx;
    Vote_Menu2[9].arg = &hselfidx;
    Vote_Menu2[10].arg = &hteamidx;

    Vote_Menu2[3].text = quadval;
    Vote_Menu2[4].text = invulval;
    Vote_Menu2[5].text = qdropval;
    Vote_Menu2[6].text = bfgval;
    Vote_Menu2[7].text = parmorval;
    Vote_Menu2[8].text = wstayval;
    Vote_Menu2[9].text = hselfval;
    Vote_Menu2[10].text = hteamval;

    if (m_mode > 1)
        Vote_Menu2[13].SelectFunc = OSP_returnMainTeam_menu;
    else
        Vote_Menu2[13].SelectFunc = OSP_returnMainDM_menu;
}

// gamex86.dll: 100328C6..10032A6B
// gamei386.so: 0005FBF8..0005FDAE
void OSP_updateBotMenu(edict_t *ent)
{
    static int  addidx;
    static int  removeidx;
    static char specval[32];
    static char addval[32];
    static char removeval[32];
    static char numbotsval[32];
    bot_t       *b;
    int         ncount;
    int         t;

    if (ent->client->resp.osp_r29c == -1)
        Q_snprintf(specval, sizeof(specval), "[SELECT]");
    else {
        for (ncount = 0, b = botlist; b; b = b->next, ncount++)
            ;

        if (!ncount)
            Q_snprintf(specval, sizeof(specval), "[NONE AVAILABLE]");
        else {
            for (t = 0, b = botlist; b && t < ent->client->resp.osp_r29c; b = b->next, t++)
                ;
            if (b)
                Q_strlcpy(specval, b->name, sizeof(specval));
        }
    }

    Q_snprintf(addval, sizeof(addval), "*Add random bots: %d", ent->client->resp.osp_r250);
    Q_snprintf(removeval, sizeof(removeval), "*Remove random bots: %d", ent->client->resp.osp_r294);
    Q_snprintf(numbotsval, sizeof(numbotsval), "Total active bots: %d", botglobals.numbots);

    addidx = ent->client->resp.osp_r250;
    removeidx = ent->client->resp.osp_r294;

    Bot_Menu[6].arg = &addidx;
    Bot_Menu[7].arg = &removeidx;
    Bot_Menu[4].text = specval;
    Bot_Menu[6].text = addval;
    Bot_Menu[7].text = removeval;
    Bot_Menu[9].text = numbotsval;

    if (m_mode > 1)
        Bot_Menu[13].SelectFunc = OSP_returnMainTeam_menu;
    else
        Bot_Menu[13].SelectFunc = OSP_returnMainDM_menu;
}

// The read-only "a vote is running" page. `vote_item` is the global the vote
// itself carries and its bits are NOT resp.osp_r254's: 1 map, 2 config,
// 4 timelimit, 8 fraglimit, 0x10 hook, 0x20 item toggles (which gets
// Proposal_Menu2 instead of this), 0x40 BFG, 0x80 Quad, 0x100 add one bot,
// 0x200 add N bots, 0x400 remove N bots, 0x800 runes, 0x1000 kick.
// `vote_value` is always the value as a string, so the numeric arms Q_atoi() it.
// gamex86.dll: 10032A6B..10032F46
// gamei386.so: 0005FDB0..000601F6
void OSP_updateProposalMenu(edict_t *ent)
{
    static char proposal1[32];
    static char proposal2[32];
    static char votingStatus[32];
    static char minimum_vote[32];
    int         bots;
    edict_t     *other;

    // Recount from scratch -- a vote can outlive the clients that started it.
    connected_clients = 0;
    active_clients = 0;
    bots = 0;
    {
        int         i;

        for (i = 1; i <= game.maxclients; i++) {
            other = g_edicts + i;
            if (other->inuse && other->client && other->client->pers.connected) {
                connected_clients++;
                if (other->client->resp.entered == ENTERED_ENTERED)
                    active_clients++;
                if (other->flags & FL_OSP_BOT)
                    bots++;
            }
        }
    }
    botglobals.numbots = bots;

    if (!connected_clients)
        return;

    proposal2[0] = 0;

    switch (vote_item) {
    case 1:
        Q_snprintf(proposal1, sizeof(proposal1), "Change map to %s", vote_value);
        break;
    case 2:
        Q_snprintf(proposal1, sizeof(proposal1), "Set server configuration to");
        Q_snprintf(proposal2, sizeof(proposal2), "%s", vote_value);
        break;
    case 4:
        if (!Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Change timelimit to OFF");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Change timelimit to %s", vote_value);
        break;
    case 8:
        if (!Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Change fraglimit to NONE");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Change fraglimit to %s", vote_value);
        break;
    case 0x10:
        if (Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Set the hook to ENABLED");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Set the hook to DISABLED");
        break;
    case 0x800:
        if (Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Set runes to ENABLED");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Set runes to DISABLED");
        break;
    case 0x40:
        if (Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Set the BFG to ENABLED");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Set the BFG to DISABLED");
        break;
    case 0x80:
        if (Q_atoi(vote_value))
            Q_snprintf(proposal1, sizeof(proposal1), "Set the Quad to ENABLED");
        else
            Q_snprintf(proposal1, sizeof(proposal1), "Set the Quad to DISABLED");
        break;
    case 0x1000:
        Q_snprintf(proposal1, sizeof(proposal1), "Kick UNKNOWN");
        {
            edict_t     *other;
            int         i;

            for (i = 1; i <= game.maxclients; i++) {
                other = g_edicts + i;
                if (!other->inuse || !other->client ||
                    other->client->resp.clientid != Q_atoi(vote_value))
                    continue;

                Q_snprintf(proposal1, sizeof(proposal1), "Kick %s", other->client->pers.greenname);
                break;
            }
        }
        break;
    case 0x100:
        Q_snprintf(proposal1, sizeof(proposal1), "Add 1 Gladiator bot");
        break;
    case 0x200:
        Q_snprintf(proposal1, sizeof(proposal1), "Add %s Gladiator bots", vote_value);
        break;
    case 0x400:
        Q_snprintf(proposal1, sizeof(proposal1), "Remove %s Gladiator bots", vote_value);
        break;
    default:
        Q_snprintf(proposal1, sizeof(proposal1), "Umm, what were we voting for?");
        break;
    }

    OSP_menuVotePercent(votingStatus, sizeof(votingStatus), minimum_vote, sizeof(minimum_vote));

    Proposal_Menu[4].text = proposal1;
    Proposal_Menu[5].text = proposal2;
    Proposal_Menu[7].text = votingStatus;
    Proposal_Menu[8].text = minimum_vote;

    if (m_mode > 1)
        Proposal_Menu[12].SelectFunc = OSP_returnMainTeam_menu;
    else
        Proposal_Menu[12].SelectFunc = OSP_returnMainDM_menu;
}

// The item-toggle variant of the proposal page: it has to show all eight
// toggles at once, so it marks the ones the vote would NOT change with a
// leading "*" rather than listing only the differences.
// gamex86.dll: 10032F46..10033452
// gamei386.so: 000601F8..0006073A
void OSP_updateProposalMenu2(edict_t *ent)
{
    static char votingStatus[32];
    static char minimum_vote[32];
    static char quadval[32];
    static char invulval[32];
    static char qdropval[32];
    static char bfgval[32];
    static char parmorval[32];
    static char wstayval[32];
    static char hselfval[32];
    static char hteamval[32];
    edict_t     *other;
    int         i;
    int         bots;

    connected_clients = 0;
    active_clients = 0;
    bots = 0;
    for (i = 1; i <= game.maxclients; i++) {
        other = g_edicts + i;
        if (other->inuse && other->client && other->client->pers.connected) {
            connected_clients++;
            if (other->client->resp.entered == ENTERED_ENTERED)
                active_clients++;
            if (other->flags & FL_OSP_BOT)
                bots++;
        }
    }
    botglobals.numbots = bots;

    if (!connected_clients)
        return;

    quadval[0] = 0;
    invulval[0] = 0;
    qdropval[0] = 0;
    bfgval[0] = 0;
    parmorval[0] = 0;
    wstayval[0] = 0;
    hselfval[0] = 0;
    hteamval[0] = 0;

    if ((Q_atoi(vote_value) & 1) == (item_settings & 1))
        Q_strlcpy(quadval, "*", sizeof(quadval));
    if (Q_atoi(vote_value) & 1)
        Q_strlcat(quadval, "Allow Quad: YES", sizeof(quadval));
    else
        Q_strlcat(quadval, "Allow Quad: NO", sizeof(quadval));

    if ((Q_atoi(vote_value) & 2) == (item_settings & 2))
        Q_strlcpy(invulval, "*", sizeof(invulval));
    if (Q_atoi(vote_value) & 2)
        Q_strlcat(invulval, "Allow Invul: YES", sizeof(invulval));
    else
        Q_strlcat(invulval, "Allow Invul: NO", sizeof(invulval));

    if ((Q_atoi(vote_value) & 4) == (item_settings & 4))
        Q_strlcpy(qdropval, "*", sizeof(qdropval));
    if (Q_atoi(vote_value) & 4)
        Q_strlcat(qdropval, "Drop Quad: YES", sizeof(qdropval));
    else
        Q_strlcat(qdropval, "Drop Quad: NO", sizeof(qdropval));

    if ((Q_atoi(vote_value) & 8) == (item_settings & 8))
        Q_strlcpy(bfgval, "*", sizeof(bfgval));
    if (Q_atoi(vote_value) & 8)
        Q_strlcat(bfgval, "Allow BFG: YES", sizeof(bfgval));
    else
        Q_strlcat(bfgval, "Allow BFG: NO", sizeof(bfgval));

    if ((Q_atoi(vote_value) & 0x10) == (item_settings & 0x10))
        Q_strlcpy(parmorval, "*", sizeof(parmorval));
    if (Q_atoi(vote_value) & 0x10)
        Q_strlcat(parmorval, "Allow Power Armor: YES", sizeof(parmorval));
    else
        Q_strlcat(parmorval, "Allow Power Armor: NO", sizeof(parmorval));

    if ((Q_atoi(vote_value) & 0x20) == (item_settings & 0x20))
        Q_strlcpy(wstayval, "*", sizeof(wstayval));
    if (Q_atoi(vote_value) & 0x20)
        Q_strlcat(wstayval, "Weapons Stay: YES", sizeof(wstayval));
    else
        Q_strlcat(wstayval, "Weapons Stay: NO", sizeof(wstayval));

    if ((Q_atoi(vote_value) & 0x40) == (item_settings & 0x40))
        Q_strlcpy(hselfval, "*", sizeof(hselfval));
    if (Q_atoi(vote_value) & 0x40)
        Q_strlcat(hselfval, "Hurt Self: YES", sizeof(hselfval));
    else
        Q_strlcat(hselfval, "Hurt Self: NO", sizeof(hselfval));

    if (m_mode > 1) {
        if ((Q_atoi(vote_value) & 0x80) == (item_settings & 0x80))
            Q_strlcpy(hteamval, "*", sizeof(hteamval));
        if (Q_atoi(vote_value) & 0x80)
            Q_strlcat(hteamval, "Hurt Team: YES", sizeof(hteamval));
        else
            Q_strlcat(hteamval, "Hurt Team: NO", sizeof(hteamval));
    } else
        hteamval[0] = 0;

    OSP_menuVotePercent(votingStatus, sizeof(votingStatus), minimum_vote,
                        sizeof(minimum_vote));

    Proposal_Menu2[3].text = quadval;
    Proposal_Menu2[4].text = invulval;
    Proposal_Menu2[5].text = qdropval;
    Proposal_Menu2[6].text = bfgval;
    Proposal_Menu2[7].text = parmorval;
    Proposal_Menu2[8].text = wstayval;
    Proposal_Menu2[9].text = hselfval;
    Proposal_Menu2[10].text = hteamval;
    Proposal_Menu2[12].text = votingStatus;
    Proposal_Menu2[13].text = minimum_vote;

    if (m_mode > 1)
        Proposal_Menu2[17].SelectFunc = OSP_returnMainTeam_menu;
    else
        Proposal_Menu2[17].SelectFunc = OSP_returnMainDM_menu;
}

// gamex86.dll: 10033452..10033485
// gamei386.so: 0006073C..00060795
void OSP_menuVotePercent(char *pct, size_t pctsize, char *out, size_t outsize)
{
    OSP_voteSummary(pct, pctsize);
    Q_snprintf(out, outsize, "%d%% Needed to Decide",
               (int)vote_threshold->value);
}

// The five "cycle a value" vote-menu leaves. They share one shape: refuse if
// another item is already staged, step the staged value with resp.osp_r264 as
// the direction, wrap it, then clear the staged-item marker again if the value
// has landed back on what is already in force. resp.osp_r254 holds which item
// is staged, one bit each: 1 map, 2 config, 4 timelimit, 8 fraglimit,
// 0x10 hook, 0x40 named bot, 0x100 bot count, 0x200 runes, 0x20 item toggles.
// "[ SELECT ]" on the voting menu: turn whatever is staged into the equivalent
// `vote <what> <value>` and run it. resp.osp_r254 is the staged-item bit, and
// every arm reads the matching staged value out of client_respawn_t.
// gamex86.dll: 10033485..100338A8
// gamei386.so: 00060798..000609D1
void OSP_proposeVote_menu(edict_t *ent, pmenu_t *p)
{
    char        value[16];

    if (!ent->client->resp.osp_r254) {
        gi.cprintf(ent, PRINT_HIGH, "No changes.  No proposal initiated.\n");
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 1) {
        // the map list can be reloaded by a config vote between the menu
        // opening and this key press
        if (ent->client->resp.osp_r290 >= 0 &&
            ent->client->resp.osp_r290 < map_size && map)
            OSP_vote_cmd(ent, 1, 3, "map",
                         map[ent->client->resp.osp_r290].name);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 2 &&
        ent->client->resp.osp_r258 >= 0 &&
        ent->client->resp.osp_r258 < conf_size) {
        // Prefer the config's description; fall back to its filename.
        if (conf_info[ent->client->resp.osp_r258][0])
            OSP_vote_cmd(ent, 1, 3, "config",
                         conf_info[ent->client->resp.osp_r258]);
        else
            OSP_vote_cmd(ent, 1, 3, "config",
                         conf_name[ent->client->resp.osp_r258]);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 4) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r2a0);
        OSP_vote_cmd(ent, 1, 3, "timelimit", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 8) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r25c);
        OSP_vote_cmd(ent, 1, 3, "fraglimit", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x10) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r260);
        OSP_vote_cmd(ent, 1, 3, "hook", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x200) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r298);
        OSP_vote_cmd(ent, 1, 3, "runes", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x20) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r2a4);
        OSP_vote_cmd(ent, 1, 3, "toggles", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x400) {
        Q_snprintf(value, sizeof(value), "%d", (char)ent->client->resp.osp_r26c[0]);
        OSP_vote_cmd(ent, 1, 3, "kick", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x40) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r29c);
        OSP_vote_cmd(ent, 1, 3, "specbot", value);
        PMenu_Close(ent);
        return;
    }
    if (ent->client->resp.osp_r254 == 0x80) {
        Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r250);
        OSP_vote_cmd(ent, 1, 3, "addbots", value);
        PMenu_Close(ent);
        return;
    }

    Q_snprintf(value, sizeof(value), "%d", ent->client->resp.osp_r294);
    OSP_vote_cmd(ent, 1, 3, "rembots", value);
    PMenu_Close(ent);
}

// gamex86.dll: 100338A8..100339DD
// gamei386.so: 000609D4..00060AAE
void OSP_changeMap_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 1) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r290--;
    else
        ent->client->resp.osp_r290++;

    ent->client->resp.osp_r254 = 1;

    if (ent->client->resp.osp_r290 == -1)
        ent->client->resp.osp_r254 = 0;
    else if (ent->client->resp.osp_r290 < -1)
        ent->client->resp.osp_r290 = map_size - 1;
    else if (ent->client->resp.osp_r290 == map_size) {
        ent->client->resp.osp_r290 = -1;
        ent->client->resp.osp_r254 = 0;
    }

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 100339DD..10033B12
// gamei386.so: 00060AB0..00060B8E
void OSP_changeConfig_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 2) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r258--;
    else
        ent->client->resp.osp_r258++;

    ent->client->resp.osp_r254 = 2;

    if (ent->client->resp.osp_r258 == -1)
        ent->client->resp.osp_r254 = 0;
    else if (ent->client->resp.osp_r258 < -1)
        ent->client->resp.osp_r258 = conf_size - 1;
    else if (ent->client->resp.osp_r258 == conf_size) {
        ent->client->resp.osp_r258 = -1;
        ent->client->resp.osp_r254 = 0;
    }

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 10033B12..10033C6A
// gamei386.so: 00060B90..00060D09
void OSP_changeTime_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 4) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r2a0 -= (int)menu_timestep->value;
    else
        ent->client->resp.osp_r2a0 += (int)menu_timestep->value;

    if (ent->client->resp.osp_r2a0 < 0)
        ent->client->resp.osp_r2a0 = (int)menu_maxtime->value;
    else if (ent->client->resp.osp_r2a0 > (int)menu_maxtime->value)
        ent->client->resp.osp_r2a0 = 0;

    ent->client->resp.osp_r254 = 4;
    if (ent->client->resp.osp_r2a0 == (int)timelimit->value)
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 10033C6A..10033DC2
// gamei386.so: 00060D0C..00060E85
void OSP_changeFrag_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 8) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r25c -= (int)menu_fragstep->value;
    else
        ent->client->resp.osp_r25c += (int)menu_fragstep->value;

    if (ent->client->resp.osp_r25c < 0)
        ent->client->resp.osp_r25c = (int)menu_maxfrag->value;
    else if (ent->client->resp.osp_r25c > (int)menu_maxfrag->value)
        ent->client->resp.osp_r25c = 0;

    ent->client->resp.osp_r254 = 8;
    if (ent->client->resp.osp_r25c == (int)fraglimit->value)
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 10033DC2..10033E80
// gamei386.so: 00060E88..00060F45
void OSP_changeHook_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x10) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    ent->client->resp.osp_r260 = 1 - ent->client->resp.osp_r260;
    ent->client->resp.osp_r254 = 0x10;
    if (ent->client->resp.osp_r260 == (int)hook_enable->value)
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 10033E80..10033F63
// gamei386.so: 00060F48..00060FFF
void OSP_changeRunes_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x200) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    // All five runes on or all five off; there is no per-rune vote.
    if (ent->client->resp.osp_r298)
        ent->client->resp.osp_r298 = 0;
    else
        ent->client->resp.osp_r298 = 0x1f;

    ent->client->resp.osp_r254 = 0x200;
    if (ent->client->resp.osp_r298 == rune_stat ||
        (ent->client->resp.osp_r298 && rune_stat))
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// Step the kick target to the next/previous connected client. resp.osp_r268 is
// the client NUMBER, and 0 / -2 are the two ends the backward walk stops and
// wraps at. The chosen client's id and name are cached in resp.osp_r26c so the
// proposal can name them even after they leave.
// gamex86.dll: 10033F63..1003426E
// gamei386.so: 00061000..0006122F
void OSP_changeKick_menu(edict_t *ent, pmenu_t *p)
{
    edict_t     *other;
    int         i;
    int         n;
    int         was;

    was = ent->client->resp.osp_r268;
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x400) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    if (ent->client->resp.osp_r264) {
        for (i = 1, n = ent->client->resp.osp_r268 - 1;
             i <= game.maxclients; i++, n--) {
            if (!n) {
                // A dead `n = -1`, faithfully reproduced.
                n = -1;
                ent->client->resp.osp_r268 = -1;
                break;
            }
            if (n == -2)
                n = game.maxclients;

            other = g_edicts + n;
            if (!other->inuse || !other->client || other == ent ||
                n == ent->client->resp.osp_r268)
                continue;
            ent->client->resp.osp_r268 = n;
            ent->client->resp.osp_r26c[0] =
                (byte)other->client->resp.clientid;
            Q_strlcpy((char *)&ent->client->resp.osp_r26c[1],
                      other->client->pers.netname,
                      sizeof(ent->client->resp.osp_r26c) - 1);
            break;
        }
        if (ent->client->resp.osp_r268 == was)
            ent->client->resp.osp_r268 = -1;
    } else {
        for (i = 1, n = ent->client->resp.osp_r268 + 1;
             i <= game.maxclients; i++, n++) {
            if (n > game.maxclients) {
                n = -1;
                ent->client->resp.osp_r268 = -1;
                break;
            }
            if (!n)
                n = 1;

            other = g_edicts + n;
            if (!other->inuse || !other->client || other == ent ||
                n == ent->client->resp.osp_r268)
                continue;
            ent->client->resp.osp_r268 = n;
            ent->client->resp.osp_r26c[0] =
                (byte)other->client->resp.clientid;
            Q_strlcpy((char *)&ent->client->resp.osp_r26c[1],
                      other->client->pers.netname,
                      sizeof(ent->client->resp.osp_r26c) - 1);
            break;
        }
        if (ent->client->resp.osp_r268 == was)
            ent->client->resp.osp_r268 = -1;
    }

    ent->client->resp.osp_r254 = 0x400;
    if (ent->client->resp.osp_r268 == -1)
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu(ent);
    PMenu_Sync(ent, Vote_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 1003426E..1003432B
// gamei386.so: 00061230..000612CC
void OSP_changeItems_menu(edict_t *ent, pmenu_t *p)
{
    int     bit;

    bit = *(int *)p->arg;
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x20) {
        gi.cprintf(ent, PRINT_HIGH,
                   "Sorry, you can change only one item at a time!\n");
        return;
    }

    ent->client->resp.osp_r2a4 ^= bit;
    ent->client->resp.osp_r254 = 0x20;
    if (ent->client->resp.osp_r2a4 == item_settings)
        ent->client->resp.osp_r254 = 0;

    OSP_updateVoteMenu2(ent);
    PMenu_Sync(ent, Vote_Menu2);
    PMenu_Update(ent);
}

// Cycle through the names in the bot config file. Selecting a name clears the
// "add N random bots" staging and vice versa, which is why each of the two
// resets the other's field before touching its own.
// gamex86.dll: 1003432B..100344FB
// gamei386.so: 000612CC..00061401
void OSP_addSpecificBot_menu(edict_t *ent, pmenu_t *p)
{
    bot_t       *b;
    int         ncount;
    int         t;

    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x40) {
        ent->client->resp.osp_r250 = 0;
        ent->client->resp.osp_r294 = 0;
    }

    for (ncount = 0, b = botlist; b; b = b->next, ncount++)
        ;

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r29c--;
    else
        ent->client->resp.osp_r29c++;

    if (!ncount)
        ent->client->resp.osp_r29c = -1;
    else if (ent->client->resp.osp_r29c < -1)
        ent->client->resp.osp_r29c = ncount - 1;
    else if (ent->client->resp.osp_r29c >= ncount)
        ent->client->resp.osp_r29c = -1;

    if (ent->client->resp.osp_r29c == -1 || !ncount) {
        ent->client->resp.osp_r254 = 0;
        voted_botname[0] = 0;
    } else {
        for (t = 0, b = botlist; b && t < ent->client->resp.osp_r29c; b = b->next, t++)
            ;
        Q_strlcpy(voted_botname, b->name, sizeof(voted_botname));
        ent->client->resp.osp_r254 = 0x40;
    }

    OSP_updateBotMenu(ent);
    PMenu_Sync(ent, Bot_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 100344FB..10034689
// gamei386.so: 00061404..00061598
void OSP_addBots_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x80) {
        ent->client->resp.osp_r294 = 0;
        ent->client->resp.osp_r29c = -1;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r250--;
    else
        ent->client->resp.osp_r250++;

    if (ent->client->resp.osp_r250 < 0)
        ent->client->resp.osp_r250 = (int)vote_bots_max->value - bots_votedin;

    if (ent->client->resp.osp_r250 + connected_clients > (int)game.maxclients)
        ent->client->resp.osp_r250 = (int)game.maxclients - connected_clients;
    else if (ent->client->resp.osp_r250 >
             (int)vote_bots_max->value - bots_votedin)
        ent->client->resp.osp_r250 = 0;

    if (!ent->client->resp.osp_r250)
        ent->client->resp.osp_r254 = 0;
    else
        ent->client->resp.osp_r254 = 0x80;

    OSP_updateBotMenu(ent);
    PMenu_Sync(ent, Bot_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 10034689..100347B4
// gamei386.so: 00061598..00061667
void OSP_removeBots_menu(edict_t *ent, pmenu_t *p)
{
    if (ent->client->resp.osp_r254 && ent->client->resp.osp_r254 != 0x100) {
        ent->client->resp.osp_r250 = 0;
        ent->client->resp.osp_r29c = -1;
    }

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r294--;
    else
        ent->client->resp.osp_r294++;

    if (ent->client->resp.osp_r294 < 0)
        ent->client->resp.osp_r294 = bots_votedin;
    else if (ent->client->resp.osp_r294 > bots_votedin)
        ent->client->resp.osp_r294 = 0;

    if (!ent->client->resp.osp_r294)
        ent->client->resp.osp_r254 = 0;
    else
        ent->client->resp.osp_r254 = 0x100;

    OSP_updateBotMenu(ent);
    PMenu_Sync(ent, Bot_Menu);
    PMenu_Update(ent);
}

// gamex86.dll: 100347B4..100347D1
// gamei386.so: 00061668..0006168F
void OSP_acceptVote_menu(edict_t *ent, pmenu_t *p)
{
    OSP_yes_cmd(ent);
    PMenu_Close(ent);
}

// gamex86.dll: 100347D1..100347EE
// gamei386.so: 00061690..000616B7
void OSP_declineVote_menu(edict_t *ent, pmenu_t *p)
{
    OSP_no_cmd(ent);
    PMenu_Close(ent);
}

// gamex86.dll: 100347EE..1003484C
// gamei386.so: 000616B8..00061731
int OSP_updateInviteMenu(edict_t *ent)
{
    // An open menu has its own copy of this pointer, but not of what it points to.
    // v2.75 had one variable for everybody, and "Accept Invitation" led to the team
    // that had invited somebody last.
    static int  num_team[2] = { 0, 1 };
    static char teamname[32];

    Q_snprintf(teamname, sizeof(teamname), "%s",
               OSP_teamNameFor(ent->client->resp.osp_r2cc));
    Invite_Menu[7].text = teamname;
    Invite_Menu[11].arg = &num_team[ent->client->resp.osp_r078 == 2];
    return 11;
}

// gamex86.dll: 1003484C..10034944
// gamei386.so: 00061734..0006181F
void OSP_inviteClose_menu(edict_t *ent, pmenu_t *p)
{
    edict_t     *other;
    int         i;
    int         tnum;

    // The same value is recomputed just below, unread in between -- a dead
    // first store, faithfully reproduced.
    tnum = ent->client->resp.osp_r078 - 1;
    PMenu_Close(ent);
    gi.cprintf(ent, PRINT_HIGH, "Invitation declined.\n");

    tnum = ent->client->resp.osp_r078 - 1;
    for (i = 1; i <= game.maxclients; i++) {
        other = g_edicts + i;
        if (!other->inuse || !other->client ||
            other->client->resp.entered != ENTERED_ENTERED ||
            other->client->resp.team != tnum ||
            !other->client->resp.osp_r2c4)
            continue;

        gi.cprintf(other, PRINT_HIGH, "%s has declined your invitation.\n",
                   ent->client->pers.greenname);
    }

    OSP_dropInvitation(ent);
}

// gamex86.dll: 10034944..100349F2
// gamei386.so: 00061820..0006190A
int OSP_updateAdminMenu(edict_t *ent)
{
    static char match_control[32];
    // Nothing in either image refers to this one.  Only its place and size are
    // evidence: real's .bss has 64 bytes here where one line needs 32.
    static q_unused char adminmsg[32];

    if (m_mode > 0) {
        Q_snprintf(match_control, sizeof(match_control), "*Match Control");
        AdminMain_Menu[9].SelectFunc = NULL;
        if (m_mode > 1)
            AdminMain_Menu[12].SelectFunc = OSP_returnMainTeam_menu;
        else
            AdminMain_Menu[12].SelectFunc = OSP_returnMainDM_menu;
    } else {
        Q_snprintf(match_control, sizeof(match_control), " ");
        AdminMain_Menu[9].SelectFunc = NULL;
        AdminMain_Menu[12].SelectFunc = OSP_returnMainDM_menu;
    }

    AdminMain_Menu[9].text = match_control;
    AdminMain_Menu[4].arg = &admin_mode_map;
    AdminMain_Menu[5].arg = &admin_mode_ban;
    AdminMain_Menu[7].arg = &admin_mode_kick;

    if (m_mode > 0)
        return 9;
    return 4;
}

// gamex86.dll: 100349F2..10034A0F
// gamei386.so: 0006190C..0006195C
void OSP_returnMainAdmin_menu(edict_t *ent, pmenu_t *p)
{
    PMenu_Close(ent);
    OSP_adminMenu(ent);
}

// The referee's select-a-thing page. resp.osp_r238 says which of the three
// admin actions is being set up and rewrites the whole menu for it; anything
// else is the mod's own "[ ERROR ERROR ]" fallback. Note the player arms index
// `game.clients` by client NUMBER while the address line indexes `g_edicts` by
// the same number plus one.
// gamex86.dll: 10034A0F..10034E00
// gamei386.so: 0006195C..00061DB5
int OSP_updateAdminSelectMenu(edict_t *ent)
{
    static char title[32];
    static char header[32];
    static char itemval[32];
    static char playeripinfo[32];
    static char actioninfo[32];
    int     which = ent->client->resp.osp_r238;     // invented name

    if (which == 1) {
        Q_strlcpy(title, "[ KICK Player Menu ]", sizeof(title));
        Q_strlcpy(header, "*Select player to KICK:", sizeof(header));

        if (ent->client->resp.osp_r290 == -1) {
            Q_strlcpy(itemval, "*[ SELECT ]", sizeof(itemval));
            Q_strlcpy(playeripinfo, " ", sizeof(playeripinfo));
            Q_strlcpy(actioninfo, " ", sizeof(actioninfo));
            AdminSelect_Menu[11].SelectFunc = NULL;
        } else {
            Q_snprintf(itemval, sizeof(itemval), "%s",
                    game.clients[ent->client->resp.osp_r290].pers.netname);
            Q_snprintf(playeripinfo, sizeof(playeripinfo), "[ %s ]",
                    g_edicts[ent->client->resp.osp_r290 + 1].osp_e37c);
            Q_strlcpy(actioninfo, "*KICK selected player", sizeof(actioninfo));
            AdminSelect_Menu[11].SelectFunc = OSP_playerAdminChoose;
        }
        AdminSelect_Menu[4].SelectFunc = OSP_playerAdminSelect_menu;
    } else if (which == 2) {
        Q_strlcpy(title, "[ *BAN* Player Menu ]", sizeof(title));
        Q_strlcpy(header, "*Select player to *BAN*:", sizeof(header));

        if (ent->client->resp.osp_r290 == -1) {
            Q_strlcpy(itemval, "*[ SELECT ]", sizeof(itemval));
            Q_strlcpy(playeripinfo, " ", sizeof(playeripinfo));
            Q_strlcpy(actioninfo, " ", sizeof(actioninfo));
            AdminSelect_Menu[11].SelectFunc = NULL;
        } else {
            Q_snprintf(itemval, sizeof(itemval), "%s",
                    game.clients[ent->client->resp.osp_r290].pers.netname);
            Q_snprintf(playeripinfo, sizeof(playeripinfo), "[ %s ]",
                    g_edicts[ent->client->resp.osp_r290 + 1].osp_e37c);
            Q_strlcpy(actioninfo, "*BAN selected player", sizeof(actioninfo));
            AdminSelect_Menu[11].SelectFunc = OSP_playerAdminChoose;
        }
        AdminSelect_Menu[4].SelectFunc = OSP_playerAdminSelect_menu;
    } else if (which == 4) {
        Q_strlcpy(title, "[ Map Selection Menu ]", sizeof(title));
        Q_strlcpy(header, "*Select new map to load:", sizeof(header));
        Q_strlcpy(playeripinfo, " ", sizeof(playeripinfo));
        AdminSelect_Menu[4].SelectFunc = OSP_mapAdminSelect_menu;
        AdminSelect_Menu[11].SelectFunc = OSP_mapAdminChoose;

        if (!map_size) {
            Q_snprintf(itemval, sizeof(itemval), "[ NO MAPS AVAILABLE ]");
            Q_snprintf(actioninfo, sizeof(actioninfo), " ");
            AdminSelect_Menu[4].SelectFunc = NULL;
            AdminSelect_Menu[11].SelectFunc = NULL;
        } else if (ent->client->resp.osp_r290 == -1) {
            Q_strlcpy(itemval, "*[ SELECT ]", sizeof(itemval));
            Q_snprintf(actioninfo, sizeof(actioninfo), " ");
            AdminSelect_Menu[11].SelectFunc = NULL;
        } else {
            Q_snprintf(itemval, sizeof(itemval), "%s",
                   ent->client->resp.osp_r290 < map_size ?
                   map[ent->client->resp.osp_r290].name : "?");
            Q_strlcpy(actioninfo, "*Load selected map", sizeof(actioninfo));
            AdminSelect_Menu[11].SelectFunc = OSP_mapAdminChoose;
        }
    } else {
        Q_strlcpy(title, "[ ERROR ERROR ]", sizeof(title));
        Q_strlcpy(header, "*ERROR IN ADMIN MENU", sizeof(header));
        Q_strlcpy(itemval, " ", sizeof(itemval));
        Q_strlcpy(playeripinfo, " ", sizeof(playeripinfo));
    }

    AdminSelect_Menu[1].text = title;
    AdminSelect_Menu[4].text = header;
    AdminSelect_Menu[6].text = itemval;
    AdminSelect_Menu[7].text = playeripinfo;
    AdminSelect_Menu[11].text = actioninfo;

    if (m_mode > 0)
        return 9;
    return 4;
}

// gamex86.dll: 10034E00..10034ECD
// gamei386.so: 00061DB8..00061E4A
void OSP_mapAdminSelect_menu(edict_t *ent, pmenu_t *p)
{
    if (!OSP_refereeOnly(ent))
        return;

    if (ent->client->resp.osp_r264)
        ent->client->resp.osp_r290--;
    else
        ent->client->resp.osp_r290++;

    if (ent->client->resp.osp_r290 < -1)
        ent->client->resp.osp_r290 = map_size - 1;
    else if (ent->client->resp.osp_r290 == map_size) {
        ent->client->resp.osp_r290 = -1;
        ent->client->resp.osp_r254 = 0;
    }

    OSP_updateAdminSelectMenu(ent);
    PMenu_Sync(ent, AdminSelect_Menu);
    PMenu_Update(ent);
}

// Step to the next/previous connected client. resp.osp_r290 holds a client
// NUMBER here rather than an index into a table, so the search skips free
// edicts and half-connected slots in whichever direction it is going.
// gamex86.dll: 10034ECD..10034FF4
// gamei386.so: 00061E4C..00061F4E
void OSP_playerAdminSelect_menu(edict_t *ent, pmenu_t *p)
{
    edict_t     *other;
    int         i;
    int         found;

    if (!OSP_refereeOnly(ent))
        return;

    found = -1;
    if (ent->client->resp.osp_r264) {
        for (i = ent->client->resp.osp_r290 - 1; i >= 0; i--) {
            other = g_edicts + i + 1;
            if (!(other->inuse && other->client && other->client->pers.connected))
                continue;
            found = i;
            break;
        }
    } else {
        for (i = ent->client->resp.osp_r290 + 1; i < game.maxclients; i++) {
            other = g_edicts + i + 1;
            if (!(other->inuse && other->client && other->client->pers.connected))
                continue;
            found = i;
            break;
        }
    }

    ent->client->resp.osp_r290 = found;
    OSP_updateAdminSelectMenu(ent);
    PMenu_Sync(ent, AdminSelect_Menu);
    PMenu_Update(ent);
}

// A referee picking a map out of the admin menu ends the level immediately --
// the same "soft" end a map vote uses, so the stats logs get a game-end record
// before the change.
// gamex86.dll: 10034FF4..10035094
// gamei386.so: 00061F50..00062019
void OSP_mapAdminChoose(edict_t *ent, pmenu_t *p)
{
    int         sel;

    // The acting leaf: this one ends the level.
    if (!OSP_refereeOnly(ent))
        return;

    sel = ent->client->resp.osp_r290;
    PMenu_Close(ent);

    if (sel > -1 && sel < map_size && map &&
        OSP_mapExists(ent, map[sel].name, true)) {
        sl_SoftGameEnd(&gi, level);
        OSP_Stats_MatchEnd("referee map change");
        manual_map = 1;
        EndDMLevel();
        return;
    }

    OSP_adminMenu(ent);
}

// The referee's admin-select leaf. resp.osp_r238 says which admin action the
// selection is for -- 2 is a ban (which hands off to OSP_rban_cmd), anything
// else is a kick, and a kicked bot goes through the Gladiator SDK's
// `removebot` rather than an svc_disconnect.
// gamex86.dll: 10035094..10035260
// gamei386.so: 0006201C..000621F1
void OSP_playerAdminChoose(edict_t *ent, pmenu_t *p)
{
    edict_t     *target = g_edicts + ent->client->resp.osp_r290 + 1;

    // The acting leaf: this one kicks or bans, and OSP_rban_cmd has no check
    // of its own because the dispatcher is what gates `r_ban`.
    if (!OSP_refereeOnly(ent))
        return;

    if (ent->client->resp.osp_r290 > -1 && target->client) {
        if (ent->client->resp.osp_r238 == 2)
            OSP_rban_cmd(ent, target->client->pers.netname);
        else if (target == ent)
            gi.cprintf(ent, PRINT_HIGH, "Sorry, you can't kick yourself!\n");
        else if (!target->inuse || !target->client ||
                 !target->client->pers.connected)
            gi.cprintf(ent, PRINT_HIGH,
                       "Sorry, player is no longer connected!\n");
        else {
            gi.bprintf(PRINT_CHAT, "%s has been kicked!\n",
                       target->client->pers.netname);

            if (server_log) {
                OSP_getPlayerAddr(target);
                OSP_logAdminLog("Referee_Kick: %s -> %s [%s]",
                                ent->client->pers.netname,
                                target->client->pers.netname,
                                target->osp_e37c);
            }

            if (target->flags & FL_OSP_NOCMD) {
                BotServerCommand("sv", "removebot",
                                 target->client->pers.netname, 0);
                // The target's own oddity, the same five instructions as in
                // OSP_kickplayer_cmd: the counter is subtracted from itself and
                // the (always zero) result clamped.
                bots_votedin -= bots_votedin;
                if (bots_votedin < 0)
                    bots_votedin = 0;
            } else {
                if (target->client->resp.entered == ENTERED_ENTERED)
                    OSP_startObserve(target);
                OSP_throwOut(target);
            }
        }
    }

    PMenu_Close(ent);
    OSP_adminMenu(ent);
}
