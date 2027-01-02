// osp_maps.c -- <INVENTED FILENAME>. maps.txt: the map queue, its parser and
// the next-map picker.

#include "g_local.h"

map_t * map = NULL;
unsigned    map_size = 0;

// The queue cursor -- a file-static, <INVENTED NAME>.
static int      cur_map = 0;

int selected_map = 0;
int next_map;

// Picks the next level and returns a freshly spawned target_changelevel for it,
// or NULL when map_queue is off / there is nothing to pick. EndDMLevel is the
// caller.
//
// The locals' names are <INVENTED>, and chosen so that VC6, which orders a frame
// by a hash of the names, gives this function the frame real has.
// gamex86.dll: 10062530..10062C05
// gamei386.so: 0006D688..0006DE2E
edict_t *NextMap(void)
{
    edict_t         *ent = NULL;
    int             total = 0;
    int             havemap = 0;
    int             passnum = 0;
    cvar_t          *use_mapqueue = gi.cvar("map_queue", "1", 0);
    cvar_t          *random_map = gi.cvar("map_random", "1", 0);
    cvar_t          *play_once = gi.cvar("map_once", "1", 0);
    cvar_t          *map_debug = gi.cvar("map_debug", "0", 0);
    cvar_t          *ignore_limits = gi.cvar("map_nocount", "0", 0);
    int             k;
    int             n;
    edict_t         *cl_ent;

    // map_queue 0 leaves the next level to the map, but not when a vote has passed for
    // another one, or a referee has picked it.  In v2.75 that came to nothing.
    if (!(int)use_mapqueue->value && !selected_map)
        return NULL;

    if (!map)
        OSP_loadMaps();

    if (map_size && !selected_map) {
        // where are we now?
        for (k = 0; k < map_size; k++) {
            if (!strcmp(level.mapname, map[k].name)) {
                cur_map = k;
                map[k].used = 1;
                break;
            }
        }

        if (!play_once || !(int)play_once->value)
            for (k = 0; k < map_size; k++)
                map[k].used = 0;

        do {
            if (random_map && (int)random_map->value) {
                // v2.75 seeded here with ftime() -- the whole seconds on Linux,
                // the milliseconds on Windows.  The draw below is Q_rand(),
                // which srand() does not feed, so the reseed did nothing;
                // Q_srand() is the one that does.
                Q_srand(time(NULL));
                cur_map = Q_rand_uniform(map_size);
                if (map_debug && (int)map_debug->value)
                    gi.dprintf("Random Map %d %s\n", cur_map, map[cur_map].name);
            }

            if (!(play_once && (int)play_once->value) &&
                !(random_map && (int)random_map->value))
                n = (cur_map + 1) % map_size;
            else
                n = cur_map;

            total = 0;
            for (k = 1; k <= game.maxclients; k++) {
                cl_ent = g_edicts + k;
                if (cl_ent->inuse && cl_ent->client &&
                    cl_ent->client->pers.connected &&
                    !(cl_ent->flags & FL_OSP_BOT))
                    total++;
            }

            // walk forward from n, wrapping, until we are back where we started
            do {
                if (!map[n].used) {
                    if ((map[n].minplayers <= total && map[n].maxplayers >= total) ||
                        map[n].minplayers == 0 ||
                        (total == 0 && map[n].minplayers == 1) ||
                        (int)ignore_limits->value) {
                        cur_map = n;
                        n = -1;
                        havemap = 1;
                        if (map_debug && (int)map_debug->value)
                            gi.dprintf("Map Found %s [fVisited = %d]\n",
                                       map[cur_map].name, map[cur_map].used);
                    } else
                        n = (n + 1) % map_size;
                }
                // The step is written out TWICE, once per else arm.
                else
                    n = (n + 1) % map_size;
            } while (n != -1 && n != cur_map);

            if (n == cur_map) {
                // nothing in bounds -- forget the visited flags and take the
                // first thing that fits on a second sweep
                if (map_debug && (int)map_debug->value)
                    gi.dprintf("Map could not be found\n");

                if (play_once && (int)play_once->value > 0) {
                    if (map_debug && (int)map_debug->value)
                        gi.dprintf("Clearing Visited flags\n");
                    for (k = 0; k < map_size; k++)
                        map[k].used = 0;
                }

                // if/else, not a ternary, and the sign fix is written out rather
                // than calling abs().
                if (random_map && (int)random_map->value)
                    n = Q_rand() % map_size;
                else
                    n = 0;
                if (n < 0)
                    n = 0 - n;

                for (k = 0; k < map_size; k++, n++) {
                    if (n >= map_size)
                        n = 0;
                    if ((map[n].minplayers <= total && map[n].maxplayers >= total) ||
                        map[n].minplayers == 0 ||
                        (total == 0 && map[n].minplayers == 1) ||
                        (int)ignore_limits->value) {
                        cur_map = n;
                        break;
                    }
                }
                havemap = 1;
            }
            passnum++;
        } while (!havemap && passnum < 2);
    } else if (map_size && selected_map) {
        havemap = 1;
        selected_map = 0;
        cur_map = next_map;
        gi.bprintf(PRINT_HIGH, "Next map: %s\n", map[cur_map].name);
    } else
        cur_map = 0;

    if (havemap && !ent) {
        if (play_once && (int)play_once->value > 0)
            map[cur_map].used = 1;

        ent = G_Spawn();
        if (ent) {
            ent->classname = "target_changelevel";
            ent->map = map[cur_map].name;
            if (map_debug && (int)map_debug->value) {
                gi.dprintf("MAP CHANGE: %d ", cur_map);
                gi.dprintf("%s", map[cur_map].name);
                gi.dprintf(" [min = %d,max = %d, players = %d]\n",
                           map[cur_map].minplayers, map[cur_map].maxplayers,
                           total);
            }
        }
    }

    return ent;
}

// gamex86.dll: 10062C05..10062DFA
// gamei386.so: 0006DE30..0006E056
void OSP_loadMaps(void)
{
    FILE    *f = NULL;
    cvar_t  *gamedir;
    cvar_t  *basedir;
    cvar_t  *mfile;

    gamedir = gi.cvar("gamedir", "tourney", 0);
    basedir = gi.cvar("basedir", ".", 0);
    {
        // No cached pointer for the default name: the literal is repeated.
        mfile = gi.cvar("map_file", "maps.txt", 0);
        map_size = 0;

        if (gamedir && basedir) {
            {
                char    path[MAX_OSPATH];
                char    *pathptr = path;

                Q_snprintf(path, sizeof(path), "%s/%s/%s", basedir->string,
                           gamedir->string, mfile ? mfile->string : "maps.txt");

                f = fopen(pathptr, "r");
                if (f) {
                    map_t   record;
                    int     ret;
                    map_t   *newmap;

                    gi.dprintf("Loading maps from \"%s\"\n", mfile->string);

                    do {
                        record.minplayers = 0;
                        record.maxplayers = 0;
                        record.used = 0;
                        ret = read_map_entry(f, record.name, &record.minplayers,
                                             &record.maxplayers);
                        if (ret >= 1) {
                            newmap = (map_t *)realloc(map,
                                                      (map_size + 1) * sizeof(map_t));
                            if (newmap) {
                                map = newmap;
                                memcpy(&map[map_size], &record, sizeof(record));
                                map_size++;
                            }
                        }
                    } while (ret >= 0);

                    fclose(f);
                } else
                    gi.dprintf("ERROR: Could not open maps list file [%s]\n", pathptr);
            }
        }
    }

    // NextMap goes on from here if the level is not in the list, and this may be
    // another, shorter one.
    if (cur_map >= (int)map_size)
        cur_map = 0;
    selected_map = 0;       // next_map was a place in the other one
}

// One line of maps.txt, tokenised a character at a time: `<map name> [min]
// [max]`, `#` starts a comment, `"` toggles quoting and `\r` is dropped.
// Returns the number of fields parsed, or -1 at end of file with nothing read.
// gamex86.dll: 10062DFA..10062FA7
// gamei386.so: 0006E058..0006E23F
int read_map_entry(FILE *f, char *name, int *lo, int *hi)
{
    int     len = 0;
    int     fld = 0;
    int     quoting = 0;
    char    word[64] = {0};
    int     c;

    do {
        c = fgetc(f);

        if (len > 0 && (((c == ' ' || c == '\t') && !quoting) ||
                        c == -1 || c == '\n')) {
            word[len] = 0;
            switch (fld) {
            case 0:
                // `name` is map_t::name
                Q_strlcpy(name, word, MAX_QPATH);
                break;
            case 1:
                *lo = Q_atoi(word);
                break;
            case 2:
                *hi = Q_atoi(word);
                break;
            }
            len = 0;
            fld++;
        } else {
            switch (c) {
            case '"':
                quoting = 1 - quoting;
                break;
            case '#':
                if (!quoting) {
                    while (c != -1 && c != '\n')
                        c = fgetc(f);
                    break;
                }
            // a quoted '#' falls through into '\r', which is dropped
            case '\r':
                break;
            case ' ':
            case '\t':
                if (!quoting)
                    break;
            default:
                if (len < 63) {
                    word[len] = c;
                    len++;
                }
            }
        }
    } while (c != -1 && c != '\n');

    if (c == -1 && !fld)
        return -1;
    return fld;
}

// `set` also latches next_map/selected_map, which is what the vote and the
// admin menu use to force a specific level.
// gamex86.dll: 10062FA7..10063067
// gamei386.so: 0006E240..0006E318
bool OSP_mapExists(edict_t *ent, char *name, bool set)
{
    unsigned    i;

    if (!map)
        OSP_loadMaps();
    if (!map) {
        if (ent)
            gi.cprintf(ent, PRINT_HIGH, "Sorry, no maps available!\n");
        return false;
    }

    for (i = 0; i < map_size; i++) {
        if (!strcmp(name, map[i].name)) {
            if (set) {
                next_map = i;
                selected_map = 1;
            }
            return true;
        }
    }

    if (ent)
        gi.cprintf(ent, PRINT_HIGH, "Sorry, \"%s\" is not available!\n", name);
    return false;
}

// gamex86.dll: 10063067..10063130
// gamei386.so: 0006E318..0006E3F5
void OSP_mapList(edict_t *ent)
{
    unsigned    i;

    if (!map)
        OSP_loadMaps();

    if (!map || !map_size) {
        gi.cprintf(ent, PRINT_HIGH, "Sorry, no maps available!\n");
        return;
    }

    gi.cprintf(ent, PRINT_HIGH, "\nAvailable maps:\n");
    gi.cprintf(ent, PRINT_HIGH, "---------------\n");
    for (i = 0; i < map_size; i++)
        gi.cprintf(ent, PRINT_HIGH, "%s\n", map[i].name);
    gi.cprintf(ent, PRINT_HIGH, "\n");
}
