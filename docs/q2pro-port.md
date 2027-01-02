OSP Tourney DM on the Q2PRO game API
====================================

This branch (`q2pro-enhancements`) is the OSP Tourney DM reconstruction with
the whole of Q2PRO's `baseq2` commit history replayed on top of it.

It is **not** the reconstruction. That lives on `main`, where the tree is
measured against the shipped `gamei386.so` and `gamex86.dll` and the
`asm_matching/` oracles still mean something. Here they do not: the astyle
pass, the retyping and the API changes mean nothing in this tree assembles to
the original images. Do not use this branch for address matching, and do not
compare it against the binaries.

Why
---

tourney is id's 3.20 game source with a large mod grafted onto it, plus the Q2
CTF SDK and the Gladiator Bot SDK as donors. It carries every rough edge that
1998 source shipped with — unbounded `sprintf` into fixed buffers, float timers
that drift, savegame code that writes raw pointers to disk, `char` arithmetic on
network input. Q2PRO has spent twenty-odd years fixing exactly that code.
Replaying its history gets all of it at once, rather than re-deriving each fix.

Method
------

Both trees descend from id's Quake II 3.20 game source, so this was a rebase
rather than a merge or a rewrite.

1. **Establish the common root.** Q2PRO's first game commit is a normalised
   copy of id's 3.20/3.21 source — tabs expanded, CRLF stripped, `qboolean`
   spellings unified, `Com_sprintf` renamed, monster frame tables re-braced.
   That normalisation was reproduced exactly (the reproduction of Q2PRO's
   import commit is byte-identical to the real one) and then applied to
   tourney's own 3.20 base, which commit `8d481e4` on `main` records unmodified
   and which is byte-identical to the copy used for the same port of Rocket
   Arena 2. Both trees now sit on the same root.

2. **Record tourney as a delta.** The reconstruction becomes a single commit on
   that root: 66 files, of which 40 are tourney's own, and 44 baseq2 files it
   does not ship at all — every monster except the shared `m_move.c`.

3. **Replay.** Q2PRO's 188 game-source commits are rebased onto that delta, one
   at a time, conflicts resolved per commit.

Step 3 is the interesting part, because roughly a fifth of Q2PRO's commits are
*mechanical*. Applying those as diffs would only reach the files baseq2 and
tourney have in common — `osp_main.c`, `osp_menus.c`, `arena`-side code, the
logging layer and the menu engine would have been left behind in the old style,
and the result would not compile once the shared headers changed underneath it.

So mechanical commits were replayed by **re-running the transformation** over
the whole tree. A file byte-identical to Q2PRO's is taken verbatim; everything
else is transformed locally with the same tool and settings Q2PRO used. The
passes replayed this way:

| pass | what it does |
|---|---|
| astyle | the "Massive coding style change" reformat |
| stdbool | `qboolean`/`qtrue`/`qfalse` → `bool`/`true`/`false` |
| qrand | `rand()` → `Q_rand()` |
| qatoi | `atoi()` → `Q_atoi()` |
| nextthink | `nextthink` seconds → frame numbers |
| timers | debounce, client, monster and misc timers → frame numbers |
| desig | positional item initialisers → designated |
| precarray | precache strings → NULL-terminated arrays |
| floatsuffix | `1.0` → `1.0f` |
| maxclients | `maxclients->value` → `game.maxclients` |
| striptrail, wsfix | the two whitespace passes |

The exception is the donor layer: the Gladiator Bot SDK's six `bl_*` files,
`botlib.h` and `anorms.h` are excluded from the *formatting* passes only. (The
RSA reference `md5c.c`/`md5.h` was in that list too; it is gone with the
NetGames USA logging that was its only caller.) They keep their upstream shape — including the
SDK's `} //end of the function NAME` idiom — but they took every API and type
change, and they compile with the same flags as everything else.

Deviations
----------

Q2PRO changes with no site in tourney, or a different one, were resolved by
hand:

* **Flood protection.** Q2PRO extracted the flood check into `FloodProtect()`
  and fixed an out-of-range read in it. tourney had already replaced that spot
  with its own inline check gated on `!team && !match_paused`. Q2PRO's function
  is adopted and tourney's gating kept: `if (!team && !match_paused &&
  FloodProtect(ent))`.

* **Jump sounds.** Q2PRO's fix tests the *previous* frame's `pm_flags`, so the
  `client->ps.pmove = pm.s` save had to move after it. tourney's `ClientThink`
  is heavily restructured, so both the test and the move were placed by hand.

* **`RF_BEAM` old_origin guard.** Q2PRO added it to baseq2's unconditional
  `VectorCopy`; tourney's equivalent is already guarded by `FL_OLDORGNOTSET`,
  so the new condition joined that one.

* **Spawn floor-clip and the 200 ms spawn hold.** Both landed in tourney's
  `PutClientInServer`/`ClientBeginDeathmatch`, which are structured differently
  from baseq2's.

* **Second powerup timer.** Q2PRO put `STAT_TIMER2_ICON`/`STAT_TIMER2` in stat
  slots 18 and 19. tourney uses every slot up to 28 — 18..21 for frags and team
  scores, 22..26 for the runes, 27..28 for the popup menus — so they moved to
  29/30, and the `if 29 … endif` block was added to all four of tourney's
  status bars as well as to baseq2's `single_statusbar`.

* **`sv_maplist`, `maxspectators`, `spectator_password`, `needpass`.** Q2PRO's
  `InitGame` registers these; nothing in tourney reads them, because it has its
  own map rotation and observer system. The registrations are kept — they still
  appear in serverinfo — and `g_local.h` says so.

* **Internal linkage.** Q2PRO made a number of baseq2 functions `static` once
  nothing outside their file called them. tourney still does, from its own
  files, so `EndDMLevel`, `DeathmatchScoreboard`, `Cmd_InvUse_f`, `Cmd_Kill_f`,
  `InitClientPersistant`, `Use_Quad` and `Use_Invulnerability` keep external
  linkage. The reverse also happens: `HelpComputer`, `PlayerSort`,
  `ai_run_melee`, `ai_run_missile`, `ai_run_slide` and the `enemy_vis`/
  `enemy_range` pair are dead here because tourney replaced their callers with
  the bot library, so they are tagged `q_unused` rather than deleted.

* **Statusbar strings.** Q2PRO reduced duplication by concatenating
  `dm_statusbar` onto `single_statusbar`. tourney's four bars are each complete,
  so none of them is concatenated — and because `osp_cmds.c` sends
  `dm_statusbar` itself, they keep external linkage instead of becoming
  file-local.

* **`monster_makron`.** Q2PRO added it to the spawn table. tourney ships no
  monster code, so the row and its prototype are dropped.

* **`Swap_Init`.** Lived in `q_shared.c`; Q2PRO's `shared.c` is
  little-endian-only and has no equivalent, so the call in `GetGameAPI` is gone.

* **The Gladiator SDK's `PMF_*` redefinitions.** `bl_main.c` redefined seven of
  them inside `BotSetPMoveState` as its own documentation of what the engine
  passes in. Q2PRO's `shared.h` defines the same seven with identical values, so
  the shadowing copies are dropped and the note kept. `botlib.h`'s
  `PointContents` slot is const-ified to match `gi.pointcontents`, which is
  assigned straight into it — a change of pointer type, not of ABI.

Not Q2PRO's
-----------

Three decisions that are this branch's own rather than replayed from anywhere:

* **`pers.spectator` goes back to `int`.** tourney also uses it as a strike
  counter: `OSP_speedCheat_cmd` increments it and `OSP_speedDetect` tests it
  against 3. In the original it was vanilla's `qboolean`, an int-sized enum, so
  counting worked. Q2PRO's conversion to C99 `bool` would saturate it at 1 and
  make the `>= 3` test unreachable, so this one field is not converted.

* **The two deliberate overruns are fixed.** The reconstruction reproduces them
  on purpose; a port should not ship them. `OSP_defaultteam_cmd` copied 128
  bytes into an 80-byte field with a `strncpy` that also never
  NUL-terminated — both copies are `Q_strlcpy` now. `OSP_startDemos` used
  `if (found++ == 2) break;`, which lets a third player write `name[2]` and
  `cids[2]`, one element past both arrays, before the loop exits; it is
  `if (++found == 2)` now, and both `sprintf`s in it are bounded — see **Bugs
  and security fixes** below, which is that end-to-end audit.

* **Team names from cvars are truncated to 15 characters.** `team_a_name` and
  `team_b_name` were `strcpy`'d into a 32-byte field; every other write to that
  field caps at 15, the `teamname` command squeezes its argument down to 15
  non-space characters, the scoreboard cell is `%15s`, and `team <name>` only
  ever compared the first 15. The cvar path is the odd one out, so it caps at
  15 too now.

NetGames USA
------------

tourney v2.75 shipped with three files' worth of NetGames USA logging:
`nglog.c` (the ngLog / ngWorldStats file writer), `ngmark.c` (the ngWorldStats
verification mark) and `q2log.c` (the event formatter), plus the RSA reference
MD5 implementation the mark was built on. It wrote two logs at once: a plain
ngLog 1.2 text log, and a second copy of the same lines XOR-scrambled a byte at
a time with an MD5 running checksum appended at close, so that ngWorldStats
could tell a doctored log from a real one.

None of that has anywhere to go any more. `Quake2.ngWorldStats.com` and the
ngStats post-processors have been offline for over twenty years, and the code
was not idle in their absence:

* `ngLog_logClose` ran `system("<cwd>/NetGamesUSA.com/ngWorldStats/bin/ngWorldStats -d ... &")`
  at the end of every map, with two unquoted 1024-byte paths built by
  `sprintf` into 1024-byte buffers.
* `ngLog_ngStatsCall` did the same for `ngStatsQ2T`, and the admin menu had a
  row that paused the whole server for a hundred thousand seconds while the
  listen-server host looked at the results.
* `ClientBeginDeathmatch` stuffed
  `cmd _ngws_client_id $ngWorldStats_password $ngworldstats_password` to every
  connecting client, i.e. it asked each player to send back the contents of
  their own ngWorldStats account password, in cleartext, to whichever server
  they happened to join.
* `q2log_clientid_cmd` took the answer with `strncpy(dst, gi.argv(1), 16)` into
  a field it never terminated.

**The mod's own remaining logging does not cover what it recorded.** The
Standard Log (`stdlog.c`, `sl_log_method`) writes one line per kill, connect,
disconnect and rename plus a map header, and nothing else: no item pickups, no
accuracy, no votes, no team events, no match settings, no observer/chasecam
transitions. And it was mutually exclusive with ngLog — `OSP_gameInit` cleared
`sl_log_method` outright whenever `nglog_logstyle` was set. The admin log
(`server_adminlog`) is a referee audit trail, not statistics.

So the events are kept, and written locally instead. `osp_stats.c` takes every
event the ngLog layer formatted — match settings, connect/enter/leave/rename,
observer and chasecam transitions, team joins and renames, votes proposed and
decided, item pickups, uses, drops and expiries, kills, suicides and team
kills, and the full per-weapon accuracy table — and appends one JSON object per
line to a file in the game directory:

    statsfile           0 = off, 1 = on (default 1)
    statsname           file name (default osptourney.jsonl)
    stats_logchat       log chat lines (default 0)
    stats_logallpickups log every pickup, not just the powerful ones (default 0)

One object per line, appended, never rewritten: safe against a server dying
mid-match, greppable, and readable by anything that can parse JSON. Player,
team and map names come off the network or out of a config file, so everything
outside printable ASCII is `\u`-escaped — tourney's "green" names are ordinary
text with 0x80 added to every byte, and a stray quote in a player name cannot
corrupt the file. Everybody has one `connect` per level; ngLog had two. No new
libraries are linked in; the game still depends on nothing but libc and libm,
and with `nglog.c` gone nothing in the tree calls `system()`,
`gethostbyname()` or `ftime()` any more.

The Standard Log is otherwise untouched and still does what it did. It is not
NetGames USA code — StdLog 1.2 is a different and unrelated format that merely
borrowed ngLog's file writer; that writer now lives in `sl_write.c` itself, so
the two logs are independent and both can be on at once.

Gone with the subsystem: 17 cvars (`nglog_logstyle`, `nglog_logstyle_working`,
`nglog_logname`, `nglog_flush`, `nglog_buffer`, `nglog_logchat`,
`nglog_logallpickups`, `nglog_logmiscpickup`, `nglog_worldstats`,
`nglog_ngstats_exec`, `nglog_ngstats_browser`, `nglog_ngstats_cfg`,
`nglog_ngstats_logdir`, `nglog_ngstats_vidrestart`, `ngWorldStats_Status`,
`__dummy_nglog_name` and the `version` lookup the log header used), one client
command (`_ngws_client_id`), the `ngWorldStats_password` field on
`client_respawn_t`, the "View ngStats (browser)" row in both menus, the
`who_paused == -3` pause state it used, and the `Stats at:
http://Quake2.ngWorldStats.com` scoreboard banner with its status bar slot.
`docs/server-settings.txt` and `docs/commands.txt` are updated to match, as are
the fifteen shipped configs.

Bugs and security fixes
-----------------------

`docs/SECURITY_REVIEW.md` on `main` is a full-source review of the
reconstruction. It exists because the reconstruction reproduces tourney's
security holes on purpose — byte-exactness means reproducing what the original
got wrong. This branch is not the reconstruction, and it does not keep them.

Everything that review lists as remotely reachable memory corruption is fixed
here, and so is everything the audit it asked for turned up afterwards.

**Remotely reachable memory corruption.**

* `OSP_kickplayer_cmd` copied the raw command tail into a 32-byte stack buffer
  with `strcpy`. Any team captain — and the first human on a team becomes one
  automatically — could smash the stack with `kickplayer <400 characters>`.
* `OSP_vote_cmd` copied the vote's value into `vote_value[64]` with `strcpy`.
  The `hook`, `runes`, `bfg` and `quad` arms validate nothing, so
  `vote hook <1000 characters>` overran it by nearly a kilobyte. Any player.
* The same function wrote the target's client id back over `gi.argv(2)` with
  `sprintf`, i.e. into the engine's own tokenizer buffer, past the end of a
  short token.
* `OSP_teamskin_cmd` did `strcpy(teams[t].skin, gi.argv(1))` into a 128-byte
  field and then `sprintf`'d the same token twice into a 256-byte one. A token
  is up to `MAX_TOKEN_CHARS`.
* `ClientConnect` and `OSP_getPlayerAddr` both `strcpy`'d the client's address
  into `edict_t::osp_e37c`, which is 32 bytes with the **referee flag** as the
  next field. An address longer than 31 characters — an IPv6 literal, which
  Q2PRO supports — granted referee status on connect.
* `OSP_sayteam_cmd` expanded `%l`, `%a`, `%h`, `%w`, `%n`, `%r` and `%t` into a
  1024-byte buffer with `strcpy`, checking only that the *start* of each write
  was still inside it. `say_team %n%n%n%n…` with enough visible players ran off
  the end.
* `OSP_startDemos` built a demo name from six `%s` fields — two team names, an
  unbounded `demo_tag` cvar and a `MAX_QPATH` map name — into `char[100]`, then
  re-formatted it in place with `"record "` and `"\n"` wrapped round a
  100-byte sanitised copy.
* `OSP_addTeamMember`, `OSP_defaultTeam` and `OSP_readdTeamMember` `sprintf`'d
  `"skin %s\n"` from a 128-byte team skin into 64- and 164-byte buffers, and
  copied a 128-byte skin into an 80-byte edict field. `OSP_defaultTeam` also
  read 48 bytes past that field with `strncpy(dst, src, 128)`.
* `read_player_entry` filled `players.txt`'s exactly-sized destinations with
  exactly-`n` `strncpy`s and no terminator, so an over-long field ran on into
  the next row of the 200-entry arrays. The same unterminated pattern was in
  `OSP_teamjoin_cmd`, `OSP_joincode_cmd`, `OSP_defaultjoincode_cmd`,
  `OSP_playerAllow` and all four `r_ban`/`r_unban` commands, and in
  `default_timelimit`/`default_fraglimit`/`default_hook`, which are 8 bytes
  each and were filled with `strncpy(dst, src, 8)`.
* `OSP_readLine` copied a 1023-byte high-score line into 64-byte locals with
  `strcpy`, which were then copied into 16-byte table fields.
* Six filesystem paths were built by unbounded `sprintf` into `char[64]`
  (`osp_config.c`, `osp_maps.c`, `osp_plist.c`, `osp_display.c`,
  `osp_hiscore.c` twice). They are `MAX_OSPATH` and `Q_snprintf` now.

**Crashes and out-of-bounds accesses.**

* `OSP_votePercent` divided by a head count that reaches zero as soon as the
  last human leaves a server with bots on it — SIGFPE, and it is called every
  frame while a vote is running.
* `OSP_updateHighScores` divided by `fraglimit` without testing it, which a
  referee can set to zero with `r_fraglimit 0`, and read `rowi` uninitialised
  when no client was in first place.
* `OSP_specbot_vote` accepted a bot index equal to the list length, walked one
  past the end and dereferenced NULL.
* `OSP_1v1Remove` wrote `p_order[-1]` when the queue was empty. It also
  shortened the queue for a client who was never in it. Q2PRO reports a client
  that drops while connecting (`GMF_WANT_ALL_DISCONNECTS`), so each of those
  cost the last player in line their place, and with only two duellists
  connected that was one of the two.
* `OSP_1v1AllowJoin` took players off their team in the middle of a duel, and
  everything scored for them after that went to `teams[2]`. The two places at
  the head of the queue each have a time limit for joining, which has to stop
  once the player is in the game. It did not for a duellist who had entered
  while alone on the server, or who had moved up since: the next player to ask
  for a turn started the clock, and by asking again after `team_nextuptime`
  seconds got into a running duel. Whether a place is taken is now read from the
  player. A time limit also moves up the queue with its player instead of
  staying behind for the next one.
* Whoever lost their connection while the next level loaded stayed in that queue
  on a server that does not say so (Yamagi Quake II). `OSP_1v1QueueCheck` takes
  them out after half a minute, but it counted from where the last level had
  ended, and never looked at the first in line, nor at somebody who had just
  played: a duellist who was gone held up everybody for `team_nextuptime` seconds
  whenever their turn came round again. `queue` had them as "[Playing]", too.
* With `client_recover 1`, a player who dropped out of a team match and came
  back after somebody had taken their place played on without a team.
  `ClientBegin` ignored that `OSP_readdTeamMember` had turned them down, and
  everything scored for them went to `teams[2]`. They come back as an observer
  now, and have their score, time and accuracy back once there is room for them
  again. A player who did get their place back was invited to a third team, and
  if they then asked for a team that was full, the answer read that team's name
  from past the end of `teams[]`. The invitation is to their own team now.
* A player who came back after the wait for them had run out
  (`team_duelrecover 1`) stopped the game for everybody. `ClientBegin` went by
  `reconn_player`, which keeps the name of the last player the game waited for,
  so it announced "Match continues" and ran the restart countdown in the middle
  of a match that had gone on without them, of the next match on the same map,
  or of the warmup. It asks `who_paused` whether the game is still waiting.
* A duellist who came back to their 1v1 match went to the end of the queue while
  they were playing. The next in line counted as the second duellist, and
  winning did not keep the one who had come back in for the next duel.
  `OSP_1v1Add` puts them back behind their opponent. If the duel ended while
  they were still loading, they have lost their place and arrive like anybody
  else.
* With `match_latejoin 0`, a player who dropped out of a match and came back
  (`client_recover 1`) was put back in their place and then disconnected as a
  latecomer, which cost a duellist the match. `ClientBeginDeathmatch` lets them
  stay now, and three more changes keep that from letting in anybody else:
  * `OSP_clearClients` clears `resp.osp_r210`, the mark of a returning player,
    when a match is over. It outlived the match it was set for: somebody still
    loading when the next match or the next level began was put on their old team
    in that one, with the score from the last.
  * `ClientBegin` empties a player's record once they are back. It used to stay,
    and gave the same place and score to whoever came next under that name.
  * `OSP_throwOut` keeps no record of somebody who is kicked.
* A player who was kicked by a vote, a referee or the mod itself counted as one who
  had dropped out. With `team_duelrecover 1` the game stopped to wait for them if
  they were in a duel or the last on their team, and they got their place and their
  score back by connecting again. `OSP_throwOut` marks them the way a ban always
  has, so there is nothing to come back to. The server's own `kick` is a lost
  connection like any other to the game.
* `r_kick` and the referee menu have a player leave the game before they kick them,
  by calling `OSP_startObserve`. That put somebody who was only watching into the
  game instead, and with `client_recover 1` they usually had that place when they
  connected again. They are kicked from where they are now.
* `kickplayer` calls `OSP_startObserve` as well, to take somebody off their team.
  While a match is running, that refuses whoever is injured: everybody read that the
  player had been removed, and they played on in the team. `OSP_makeObserver` takes
  them out whatever state they are in. A captain who names themselves goes by the
  rules of `observe` as before. A bot that was picked by its number was announced
  under that number, and stayed; the command goes by its name now.
* Somebody whom `kickplayer` had taken off a locked team was back on it at once, with
  `observe`, by typing `chasecam` or `autocam` a second time, or with the menu rows that
  leave those modes. `OSP_readdTeamMember` puts whoever steps out to watch back on their
  team, locked or not, and did the same for them. `resp.osp_removed` tells the two apart
  now. A removed player can come back once the team is unlocked or they are invited
  again, and with the joincode, which the captain can change. A locked team was open in
  a few more ways, and everything asks `OSP_isLockedOut` now:
  * An invitation from one team got its owner into the other one, too, and "Accept
    Invitation" led to whichever team had invited somebody last: the menu had one
    variable for everybody.
  * `OSP_defaultTeam` put people on the team whose name or skin their client has as its
    default. The mod sets both for everybody who joins a team, so whoever had been on a
    locked one got in as long as the other one was not locked.
  * If the team that was not locked was full, `OSP_addTeamMember` put one more on it.
* The mod kicks or bans somebody by sending their client `svc_disconnect`, and takes
  them for gone. Q2PRO drops whoever is sent that. Yamagi Quake II leaves it to the
  client, and one that stayed still had a say: it could talk, it got back into the
  game with `observe` or `team <name>`, and it was there again after a map change.
  If a bot was given its place, the client spoke as that bot. The game ignores
  whoever is out (`OSP_isOut`) now, and has the server drop those who are still
  there after five seconds (`OSP_dropThrownOut`).
* The server reports when somebody who was kicked is gone, and `ClientDisconnect` had
  them leave a second time then. Everybody was told that " wimped out and left.",
  without a name, and it was in the admin log and the statistics as well. They leave
  only once now.
* `match_latejoin 0` and `1` close a match to everybody who is not in it when it
  begins, but only `join` in match FFA and two rows of the menus, "Join <team>" and
  "Enter the Game", went by that. Whoever was watching got in with `observe`, by
  typing `chasecam` or `autocam` a second time, or with the menu rows that leave
  those modes, and with `team <name>` if that team was unlocked. All of them ask
  `OSP_refuseLatecomer` now. A player who has left this match to watch
  (`resp.osp_left_framenum`) can still come back to it, and so can somebody who is
  invited or has the joincode.
* With `match_latejoin 0`, a referee who connected during a match (`ref_status 1`)
  was disconnected as a latecomer before their client could give the password. If
  the server has one, `ClientBeginDeathmatch` waits for that answer now, for ten
  seconds at most (`resp.osp_answer_framenum`). Until then the client can only
  watch, and `OSP_turnAway` sends away whoever is no referee.
* With `referee_enable 1` and no `referee_password`, the first client to connect in
  a match mode crashed the server: the setting had no default, and
  `OSP_isreferee_cmd` read it through a null pointer. On Yamagi Quake II, whose
  `gi.cvar` returns nothing at all without a default, it crashed with a password
  too.
* Somebody who connects as a referee (`ref_status 1`) never plays, says
  `commands.txt`, but only the two rows "Join <team>" and "Enter the Game" of the
  menus went by that. They got in with `observe`, `join` or `team <name>`, by typing
  `chasecam` or `autocam` a second time, or with the menu rows that leave those
  modes, and in match FFA with the fire button after a map change. All of them ask
  `OSP_refuseReferee` now. In 1v1 a referee does not stand in line any more, where
  whoever was behind them had to wait for a duel until their time to join was up.
  A player who drops out of a running match and comes back with `ref_status 1`
  still plays on, and counts as one who typed `referee <password>`.
* A server knows nothing of bots, and may give somebody who connects the place of
  one. `BotMoveToFreeClientEdict` moves the bot to another place then. It copied the
  `edict_t` together with the pointer to the old `gclient_t` and the server's links,
  and cleared both, which crashed the server. The bot moves with everything it has
  now: its skin, its rockets, its place in the 1v1 queue, and whoever follows it. The
  library is told that one bot leaves and another one comes, because in the original
  library a bot stands still after `BotMoveClient`.
* A bot could be given the place of somebody who was still loading: `G_SpawnClient`
  took every place for free whose player was not in the game yet. With
  `bots_autoload` the bots come a few seconds into every level, so whoever loaded
  slowly could lose their place on a server that was nearly full. They then spoke and
  moved as that bot. A place that somebody is on their way to is theirs now
  (`OSP_isLoading`), and a bot comes when there is another one. Two things follow:
  * If the only other place belongs to somebody who is loading, a bot cannot make
    room, and whoever connects is refused as on any full server.
  * Yamagi Quake II does not tell the game when somebody gives up while they are
    loading, so there a place is kept from bots for ten minutes at most
    (`OSP_countLoading`).
* Bots stood still once another one had been taken out. They only get to think while
  `botglobals.numbots` says that there are any. `ClientDisconnect` counts those that are
  left, and `BotDestroy` took one more off: the last bot stood around until somebody
  disconnected, and one that was added after the last had gone never started.
* After `gamemap`, which takes the bots along, all of them stood still. `BotSpawn` did
  not count them, and it left out `FL_BOTCLIENT`, so they counted as people from then
  on: a vote needed their say, and a level with nobody but bots on it did not end after
  an hour. A pause outlasted the level then, see below, and a bot that had to make room
  for somebody before the new level went on stood still for as long as the last one had
  lasted: the library still had its clock. `SpawnEntities` gives it the new one.
* A bot went on fighting somebody who had left, who had gone to watch with `observe` or
  `chasecam`, or who was a bot that had been taken out. The library keeps what it was
  told last of an entity, and `G_RunFrame` tells it nothing more of any of them. The bot
  shot at the place where its enemy had been, and one that is not good at fighting
  stands still for that. `BotLib_BotLoseClient` tells the library, once, that they are
  far away. The bot looks for them for a while then, as it does with anybody who gets
  out of its sight.
* Bots fought with nothing but the blaster on Q2PRO, and saw walls where there were none.
  The library is as it was built in 1999, and two of the structures that go to it had got
  another layout here. In `bsp_trace_t` two fields were a `bool` of one byte, where the
  library has an int, so it read every trace wrongly, on both interfaces. And on the new
  one a player has 64 stats, not 32, so it looked for every item 16 places further on in
  the inventory. `botlib.h` spells both out as the library has them now, and the build
  stops if a size is not the library's.
* `teamhelp` and `checkpoint` copied the word behind them into 144 bytes on the stack,
  whatever its length. Any player could bring the server down with 150 characters. And
  the arguments of a command were looked up in a table with 20 places, whatever their
  number: `talkto` with more than 18 words sent the server's memory to another player.
  The Gladiator SDK's other copies have a limit now, too: what a bot says and the line
  of a bot file (150 characters), a bot's name (32), and every message on its way to the
  engine. Such a message is cut to 1023 characters. Q2PRO threw longer ones away.
* A bot command that had fewer arguments than the game asked for got the rest from
  whatever a client had sent last.
* When several bots were added at once, the same one could come twice, with one name for
  both. And the twelfth with a name got no name at all: the number behind it was one
  character that is counted on, and that had become a semicolon.
* Whoever fired a shot may be gone when it kills, and `ClientObituary` told them of the
  kill all the same. Once a bot has been taken out the server has no client in its
  place, and Yamagi Quake II ended with a fatal error; Q2PRO ignores such a message. A
  trigger that shows its message a moment later did the same. `Bot_cprintf` and
  `Bot_centerprintf` send nothing to a place where nobody is. In a team match the kill
  counted for a team, too. Somebody who had left theirs, or who only watched by then,
  has number 2, which is past the end of `teams[]`, and everybody who watched read a
  score in place of the game's name. A bot that was gone had number 0, so the first team
  got a point or lost one. Such a kill counts for no team now.
* If everybody left while the final scores were shown, the server stayed there until
  somebody connected, because it takes a client that is there to end that. The next
  level comes at once now, as it does if nobody was there when the level ended.
* Whoever had joined in the last ten seconds of a level kept the welcome text on their
  screen until the next one, and did not see the final scores. Neither did anybody who
  was looking at the match info, at old scores or at a player's page when it ended.
  `BeginIntermission` puts the board back for everybody.
* On a server that stays on its level (`dmflags 32`) the level's clock goes on from one
  round to the next, and without a match (`match_mode 0`) every round was timed by it.
  Once `timelimit` had been hit, all the others were over as soon as they began, and one
  that came after a `fraglimit` only had what was left of the time. `sync_time` and
  `sync_frame` say when a round began, as they do for a match.
* After a vote for another configuration the server never went back to its usual one,
  although that is what `vote_config_default` is for once nobody is there. v2.75
  restarted the server to change the configuration, and after that `__current_config`
  said "default" again, so it never went back either. Here it is `gamemap` that loads
  the next level, and the mark of the vote (`manual_map`) stayed for good: every later
  level ended as if it had been voted away. A limit or a hook that somebody had voted
  for outlasted the level in spite of `vote_carryover 0`, no high scores were kept,
  `nextlevel_default` was cut to 15 seconds, and the board said "[ Voted server config
  change ]" after every duel and team match. The level that follows the vote takes the
  mark back now.
* A configuration that had been voted for only took effect in part. The game reads most
  of its settings once, when it starts, and v2.75 started anew for such a vote. With
  `gamemap` the library stays, and went on with what it had read: after a vote for
  `my_instadm.cfg` nobody had a railgun. The mode and what is read where it is used were
  the new ones, but not the weapons, items, health and ammunition that somebody starts
  with and how much they can carry, the armour values, names, skins and hooks of the
  teams, who can hurt whom, the bots, the three logs, the list of allowed or banned
  players, and the mode and features that the server tells a browser. `SpawnEntities`
  calls `OSP_configChanged` ahead of the first entity now, and that runs `OSP_gameInit`
  again. What outlasts a level stays as it is: the scores of the last game, the line in
  1v1, referees, and whom they have banned, which is written down nowhere. Four things
  to know:
  * `maxclients`, `cheats` and whatever else the server only takes over when it starts
    still need a restart.
  * Whoever is on the server stays there. v2.75 had everybody connect again, and turned
    away whoever did not know the new `password` or was not on the new list of players.
  * A setting that a file does not mention keeps its value, as it did in v2.75.
  * If the file has a `map` in it, the server starts anew after all (Q2PRO only when a
    setting like `maxclients` is waiting for that), and used to forget that it should go
    back once nobody is there. `ShutdownGame` takes care of that.
* If the other configuration had a shorter list of maps, `NextMap` could go on from
  behind its end, and with `map_random 0` the server hung if no map in it was for so few
  people. `OSP_loadMaps` begins at the top then.
* Somebody who declined the invitation to a locked team could still get onto it, in the
  same ways as somebody whom `kickplayer` had taken off. To `OSP_readdTeamMember` the
  team that invites is the one they have been on, and it stayed that after they had said
  no. If they had been on the other team, they could not get back to that one any more.
  `OSP_dropInvitation` puts back what was there before, also when the team is full by
  the time they say yes.
* After `gamemap` from the console during a pause, the next level was paused as well,
  until somebody typed `sv mpause` again. If it was a captain's time-out, or a player
  was waited for, it went on once their time was up. The pause ends with its level now.
* After `gamemap` from the console a level had more of the last one than that, because
  only a level that comes to its end tidies up, in `OSP_endClean`. The clock on the
  screen stood still for as long as the last level had lasted, and nobody was told any
  more that ten, five or one minute remained. A vote that had been running could still
  pass, and until its time was up there was no other. Everybody was counted twice.
  Whoever had left before the change and came back after it was in the game with their
  old score. In 1v1 whoever was next in line had to wait for as long as the last level
  had lasted before they could take the place of somebody who did not want to play. A
  team that had got another name kept it on the screen, and overtime that one match had
  used up was missing in the next. `SpawnEntities` calls `OSP_levelReset` for every
  level now, which is that part of `OSP_endClean`. And if somebody's hook was out at that
  moment, whatever has its number on the next level vanished from there, an item or a door,
  as soon as they arrived.
* Somebody who is still loading a level is not in it, and what the game has of them is from
  the last one. Q2PRO tells it when they give up, and `ClientDisconnect` took them for
  somebody who was playing: a rune of theirs appeared in the middle of the new level, the
  logs had them leave it, and in regular DM they came back into the game with the score
  from the level before. If they changed their name while they loaded, a place in the next
  duel had it, although they had not asked for one.
* If one of two players left the game while the countdown ran, the match could begin with
  the other one alone. In a qualifier it always did when they disconnected. With teams and
  in 1v1 it did when they chose to observe from the menu, or had just pressed F1:
  `OSP_notready_cmd` takes the countdown back, but it has a limit on how fast somebody may
  type, and then it did nothing at all. Now that only limits how often everybody is told.
  In a qualifier the countdown still goes on when somebody leaves, as long as two are there.
* A vote that still ran when the countdown before a match was over was only switched
  off, and what was left of it got into the next one. Whoever had voted was told "You
  have already voted!", the old "no" votes counted, and a mistyped `vote` during the
  match brought the old one back, with whatever had been typed. `OSP_checkSync` ends it
  now like a vote whose time is up: the menu that shows it closes, and the statistics
  have it as failed.
* On Q2PRO the high scores of the level that the server starts with got lost. Its
  setting for the port is `net_port`, and `port` has the right number only once the
  first level has been loaded. Until then the game asked for port 27910, read the scores
  from that folder, and at the end of the level wrote them over those in the right one.
  `OSP_serverPort` asks for `net_port` first. The logs have the right port, too.
* `OSP_DoRankSort` scanned `i <= game.maxclients` and read
  `game.clients[game.maxclients]`.
* `OSP_showScores` and the three team scoreboards in `osp_teams.c` capped
  their page with `>` where the terminating NUL needs `>=`.
* `OSP_showScores` dereferenced `chase_target` in three arms without testing
  it; the fourth arm tests it, which is how the omission shows.
* `teams[]` has two entries and `resp.team` is 2 for a client on no team;
  `p_camera.c`, `g_chase.c`, `g_combat.c`, `osp_hook.c`, `osp_menus.c` and
  `ClientUserinfoChanged` all indexed it without checking. There is one
  `OSP_teamNameFor()` for that now.
* `p_acc[]` is indexed by a client id that is `-1` until
  `ClientBeginDeathmatch` hands one out; five sites did not check.
* `OSP_setMOTD` read `fgetc` into a `char` and compared it against `-1`, which
  is never true where `char` is unsigned. On arm and aarch64 — both of which
  Q2PRO builds for — the skip-to-end-of-line loop never terminated.
* `OSP_menuVotePercent` cast a 32-byte menu text buffer to `edict_t *`, passed
  it as an entity, and `sprintf`'d through it. It takes a `char *` and a size
  now.
* `ClientUserinfoChanged` stored a frame number in the Gladiator SDK's
  `char *charname` and cast it back through `int`, which does not round-trip on
  a 64-bit build. It has its own `int` field now.
* `NextMap`'s random map picker called `srand()` and then drew from `Q_rand()`,
  which `srand()` does not feed. It calls `Q_srand()`.
* `OSP_playerAllow` scanned `i < game.maxclients` for a duplicate name, so the
  last client slot was never checked, and matched ban addresses by plain
  prefix, so banning `1.2.3.4` also banned `1.2.3.40` through `1.2.3.49`.
* `OSP_joincode_cmd` announced a new joincode to `t < game.maxclients`.
* `OSP_recoverClient` passed a client index to `OSP_teamCount()`, which takes a
  team number, so whether a duellist was let back into their match depended on
  the order in which everybody had connected. It asks whether the team they
  dropped out of still has room for them.
* `sl_WriteStdLogDeath` passed NULL to `%s` when the world killed a player with
  a cause it had no name for, tested `FL_OSP_BOT` where its two siblings test
  `FL_BOT`, and did not check that the victim was a client at all.
* `OSP_talkto_cmd` carried its own copy of vanilla's flood check, including the
  out-of-range `flood_when[]` index Q2PRO fixed in `FloodProtect()`. It calls
  `FloodProtect()`.
* `OSP_teamskin_cmd`'s bot arm rewrote the *caller's* userinfo rather than the
  bot's, with a skin indexed by the client loop counter rather than by the
  team — walking off the end of `teams[]` for every client past the second.

* A rocket or a grenade could hit when its owner had dropped out and somebody was
  loading in their place. The hit was counted under client number -1 then, in front of
  `p_acc[]`: with a quick `reconnect` anybody could write there. And a
  `target_blaster`, which is no player at all, ended the server with its first shot.
  Every weapon asks `OSP_accuracyOf` now, and what such a shot does counts for nobody.
* `oldstats` listed everybody who had ever been in a match on that server, and wrote
  the fifth and the sixth name as one word.
* From the 128th connection on a level, everybody had number 127. A vote to kick one of
  them kicked them all, `accuracy` showed one line for all of them, and whoever dropped
  out of a match could come back as somebody else. There are as many numbers as clients
  now, and one that nobody has is used again.
* Yamagi Quake II and id's own server call `ClientBegin` whenever a client sends `begin`.
  That took a player out of a fight, unharmed and as often as they liked, and counted
  them once more each time. Those servers also pass on the commands of a client that is
  still loading: it could `join` and be counted as playing without being there, and vote
  twice. And when a client connects again before the server has missed it, id's server
  gives it its old place without a word to the game, which then had the player twice: in
  the count, in their team and in the line for the next duel. `ClientConnect` ends the
  old session first, and the other two are ignored, as they always were on Q2PRO.
* `vote addbots 2147483647` ended the server once one bot had been voted in. What fits was
  compared with the sum of both numbers, which is negative then, and the server set about
  adding two billion bots.
* The votes for and against were two numbers that only went up. The vote of somebody who
  left stayed in them, so that anybody could carry a vote alone: vote, leave, connect
  again, vote once more. `OSP_countVotes` counts the votes of those who are there.
* A vote failed when the "no" votes, divided by the *percentage* of the "yes" votes, came
  to more than `vote_threshold`. 2 of 32 players could end one, and 7 of 10 could not when
  the other 3 had said "yes". It fails now as soon as it cannot pass any more. Whoever
  watches a match was not among those that the percentage is of, and could vote with
  `vote_countspectators 1` all the same. They have no say until the match is over now, as
  the documentation has it. The voting menu asks the same question as `vote`.
* A number that was voted for was checked as a number, and kept as it had been typed.
  `vote timelimit 1e9` read "1 minute(s)" to everybody and set a billion, and
  `vote hook 0x1` read DISABLED and turned the hook on.
* When one of the bots that had been voted in was taken out, the game forgot the others.
  They could not be voted out any more, as many could be voted in again, and when the
  last player left only one of them went.
* "Voting now disabled." at the beginning of a match was not so: whoever plays can vote in
  it. It is only said now when a vote has been ended, and that this is what happened.
* `r_banaddr ""` threw everybody off the server, the referee included, because every
  address begins with nothing. `r_unbanaddr ""` took every ban off the list that had only a
  name. And `r_banaddr 1.2.3.4` threw out 1.2.3.40 as well, which could connect again.
* With `player_ban 1` the list has those who may come in, and `r_ban` put the banned player
  into it. What a referee adds is a ban in both modes now. It also stays when the list is
  read again with `sv playerlist` or `player_reload`, and somebody who is on the list already
  goes as well.
* Nobody's address was ever found in the list, or in that of `sv addip`, on a Yamagi
  Quake II server, which writes `[1.2.3.4]:27901`. With IPv6 every client had the same one,
  `[2001`, so that a ban was for all of them. `OSP_plainAddress` knows the ways in which the
  servers write an address.
* Only the first 50 lines of `players.txt` were read, without a word about the rest, although
  there is room for 200. `r_banlist` showed referees the players' passwords.
* The server asks every client whether it is a referee, and took any number of answers.
  Passwords could be tried out that way without a trace in the log. It takes one now.
* `r_kick 3vil` was for whoever had number 3 if nobody had that name, and a name in quotes
  was never found by `r_kick`, `r_ban`, `invite`, `kickplayer` and the others that take
  everything behind them as the name.
* One client could empty a server that is not Q2PRO. A team with another name, somebody who
  goes to watch and comes back, a message to the team: everybody hears of it, and nothing
  limited how often. Id's server and Yamagi's keep 1384 bytes for what has to arrive, and
  drop whoever is to get more. 400 commands took a third of a second, and then nobody was
  left. A client has eight of these commands at once and three a second after that now
  (`OSP_tooManyCommands`). What one does while playing is not limited.
* The same 1384 bytes were too few for a long list: `r_banlist` with sixty entries or
  `vote map` with as many maps got whoever asked for it dropped as "overflowed". On those
  servers what does not fit at once goes out over the next frames (`PrintForClient`).
* In a pause lava and slime went on burning those who stood in them, until they were dead,
  and the last seconds of a powerup could be heard ten times a second. Everybody really
  stands still now.
* Menus could not be used in a pause. What keeps a key from being read twice, and what draws
  the menu again, went by the level's clock, which stands still then. And if it had stopped
  at the wrong frame, one in 32, every open menu was sent ten times a second. Both go by
  `osp_frames`, which doesn't stop.
* What nobody can do in a pause was said aloud instead: everybody read "use rocket
  launcher". The same went for the keys that `match_strictmode` has no use for. `drop`,
  `weaplast` and `droprune` worked in a pause.
* When a referee stopped a match during a pause, nobody could move in the warmup either. And
  whoever watched by then went into the next match with their frags of this one.
  `r_allnotready` in the middle of a match is `r_stopmatch` now: it left the score of the
  teams. `sv allnotready` in free play led to a warmup without an end.
* `say_team` looked up what is near somebody, and whom they see, as often as a message asked
  for it, which could be a few hundred times. A `%` at the end read on behind the message,
  and one that belongs to no word disappeared.
* `invprev` with nothing selected looked in front of the inventory, and `invuse` took that
  for an item that one has. `give` crashed the server if the item is not allowed there.
* A Quad that somebody had dropped was good for ten times what was left of it: 235 seconds
  instead of 23. Its time was still divided by the length of a frame when it was in frames
  already.
* When all items of a team had been forbidden while one of them was away, `DoRespawn` went
  past the end of the team and the server crashed. When the item of a team that could be
  seen was voted away, nothing came in its place any more. And if the first two of a team
  were not allowed on a level, the third never came.
* `dmflags` against armor, health and the BFG left those alone that are in a team, like the
  body armor on q2dm8 and the BFG on q2dm2.
* On a server that stays on its level (`dmflags 32`), a new round made everything think at
  once, not only the items: a grenade in the air went off, a lift stopped short, and every
  door that opens by itself got another trigger. `EndDMLevel` left an entity behind, too. So
  each round added some, three on q2dm6, until there was no room for more and the server
  ended.
* When runes were voted for in the middle of a game, what somebody had dropped was taken for
  a place where runes appear, and after it was gone so was whatever had got its number. A
  vote for the BFG or for power armor brought cells to that level only.
* The autocam has a list of those who play, and whoever went from playing to `autocam`
  stayed in it, once more each time. The camera of the others then showed somebody who only
  watched. When whoever it showed left or went to watch, `autocam follow` stayed with them
  for good, and in normal mode the camera stood still. It looks for somebody else at once
  now.
* In the normal mode the camera moves with its player for the first three of 15 seconds and
  for the last five, and stands still in between. The port took 15 - 3 and 5 seconds for
  frames, and it moved nearly all the time.
* `observe`, `chasecam` and `autocam` with a menu open left the menu in memory until the
  end of the level, and whoever used them while watching got the time that they had watched
  added to the time that they had played.
* The statistics had the old and the new name of a player the wrong way round. A name with
  more than 15 characters was taken for a new one whenever that client changed anything,
  and one that only differed in upper and lower case was not taken at all. Whoever had no
  name, or one of spaces, was listed without one; they are "unnamed" now.
* What a client sends gets into the administrator's log, such as a wrong password, and with
  a line break in it anybody could write lines of their own: "Referee_Enable: somebody".
  The year in it, and in the names of demos, was 127.
* Whoever looked at a player's page on the scoreboard, or opened it, when that player had
  left used their selected item for it: `OSP_showPlayer` went back to the list by way of
  `invuse`. A Quad was gone that way.
* While somebody waited for a free place to spawn, every move of theirs took one of the
  eight bodies on the level away, and so did whoever joined the game (`respawn`).
* As long as nobody else was there, nobody was ever spawned at the last two places of a
  level. Two are left out for being the closest to somebody, and they were also taken off
  the number if none is.
* Bots had the skin of a qualifier without `qualifier_forceskins`. The board before a match
  put its rows in order by the wrong players. A newcomer was not taken for the third in 1v1
  unless the first team had somebody. The leader of free play could be told to be ahead of
  a score that was not anybody's. Somebody without a frag got into an empty table of high
  scores. A sound that the server had played could swallow the command after it, for want
  of an end of the line. A team mate could be "seen" from two points outside of their box.
* With more `maxentities` than the engine has, and many clients, the number of entities
  was limited before the number of clients was known.
* Whoever won a duel could be announced, and written down, under the other one's name. A
  slot of 1v1 is called what its duellist is called, but v2.75 left it its old name if the
  other slot had theirs, be it from the duel before: it was enough for the same two to come
  back in the other order, or for one of them to move over while they were alone.
  `team <slot>` never changed the name at all.
* The waiting line of 1v1 had room for 25. Whoever connected when it was full was not in it
  then or later, however short it became.
* `team <name>` and the menu took somebody off one team and put them on the other without
  the rest that goes with it. If they were its captain, the old team had none any more. If
  they were its last player and it was locked, it stayed so, and nobody could get onto it
  until the level ended.
* A team could have more than `team_maxplayers`: for anybody with its joincode or an
  invitation, and with `match_latejoin 3` for everybody, in warmup, too.
* With `match_latejoin 0` or `1`, `team <name>` was a way around the invitation that
  `switchteam` asks for. And a player who had gone to watch could come back with
  `observe`, but not with `join` in match FFA nor with "Join <team>" or "Enter the Game"
  in the menus, which said that they were latecomers.
* `switchteam` told a player that they were the captain of their new team, and took it away
  from them in the same moment. It also left them invited, so that nobody could invite them
  back. To change teams with the menu set a player's score to what it had been when they
  last went to observe.
* A referee who named the present captain as captain left the team without one, and a
  captain could hand the captaincy to a bot, who never gives it back.
* `team_lockskin 1` kept the mod from asking a client for a skin of its own, but it took one
  from whoever sent it all the same. Somebody with a `default_teamname` and a
  `default_teamskin` that no team had was put onto a team with players on it, the first one
  if there were two; commands.txt and the menu promise them the empty one, and the smaller
  one is right if there is none.
* A team could have no name or no skin, or the same skin as the other one: `teamskin
  "male/grunt;"` was not the same until the `;` was taken out of it.
* `team` alone told somebody who was waiting for a duel that it was not their turn, and
  the statistics had a player who rejoins a team join none.
* If a match was tied below zero when the time was up, at -1 to -1, "Sudden Death mode in
  effect" was announced in every frame until somebody died. `frag_offset` was the score of
  both teams plus one, and 0 of it means that there is no sudden death.
* A name in `players.txt` that is reserved for an address was for anybody who claimed to
  have it. The server writes the address of a client into its userinfo when it connects,
  but v2.75 also read it there when somebody changed their name, and then the userinfo is
  what the client has sent. The address from the time they connected counts now.
* A vote for a map came to nothing with `map_queue 0`, and so did `r_map`: everybody read
  that it had passed, and the level that the map names came next.
* Whoever had the voting menu open when a vote for the item switches began, and went on to
  one of its pages, read "Umm, what were we voting for?".
* The text of a vote for the item switches had "team damage" on or off by `team_hurtself`.
* With `g_protocol_extensions 1` the server lost every client as soon as somebody fired a
  shot. The messages that the game writes go through the bot layer, which wrote
  positions as they were in 1997, and Q2PRO reads 15 bits or 23 then
  (`Bot_WriteCoord`). More than 255 models, sounds or pictures, which a level can have
  with it, were an error that ended the game: the bots know nothing of the rest now. And
  the texts of the status bar had fixed numbers, `0x620` to `0x62a`, which are models in
  that layout; they are counted from `game.csr.general`.
**`match_mode` was never range-checked.** It selects the ruleset and only 0..3
exist, but all three of its read sites took `(int)match_mode->value` raw and the
mode chain in `OSP_gameInit` ended in a catch-all `else`. Anything outside the
range was therefore announced as 1v1 -- on the console, and to every client and
server browser through the `CVAR_SERVERINFO` `match_type` -- while none of the
34 `m_mode == 3` branches ran. `match_mode 4` still satisfied `m_mode > 1`, so
it advertised a duel and played a team game with `team_maxplayers` left
unclamped; `match_mode -1` failed that test, so it advertised a duel and played
a free-for-all with the match state machine switched on. There is one
`OSP_matchMode()` now, which clamps to 0..3 and writes the clamped value back,
called where the settings are read and by `SpawnEntities` -- `InitGame` runs
once per game library load and `SpawnEntities` per map, so a live
`set match_mode 4` would otherwise reach the next map unvalidated. The chain's
final arm tests `m_mode == 3` like the other three test theirs.

**Hidden and hostile behaviour.**

* `ClientConnect` built the string `\name\` byte by byte, so that it never
  appeared in the shipped binary's `.rodata`, and tested whether a client's
  userinfo happened to *begin* with the name key. The result was sticky for the
  whole connection, and its one consumer kicked the player with
  `"%s was kicked for using a BOT!"` the first time they fired. Userinfo key
  order is a consequence of client cvar registration order, so this is a test
  of which engine build somebody runs, not of anything they did — any engine
  that differs from whatever OSP tested against has every one of its users
  auto-banned and publicly accused on their first shot. It is gone, along with
  the `client_respawn_t` field it set.
* `OnBotDetection` and `OSP_speedDetect` both ended by unicasting a *random*
  `svc_*` command byte followed by zero to two random operand bytes, and only
  then a `svc_disconnect` — a deliberate attempt to desync the receiving
  client's protocol parser. Both send the disconnect and nothing else now.
* `OSP_isreferee_cmd` compared the referee password with `strncmp` over
  `strlen(password)`, so anything starting with the password authenticated, and
  *disconnected* a client whose password did not match — so a stale
  `ref_passwd` in somebody's config locked them out of the server entirely. It
  is a whole-string `strcmp` and a silent refusal now. It also reached
  `greenname` by indexing 16 bytes past `netname`.
* `OSP_speedDetect` passed an `int` to a `%f` conversion in the admin log.

**Timer units.** The `nextthink` and `timers` passes in the table above retype
every timer from a float count of seconds to an `int` count of frames. That
makes a field's type stop saying what its unit is: `int nextthink` and
`int timestamp` hold frames, `float level.time` holds seconds, and mixing them
compiles silently and runs wrong by a factor of ten. A mechanical pass can
convert a write without its matching read, or miss a file its diff never
touched, and nothing complains -- not the compiler, not a boot test, not an
entity census, because none of those waits for a think.

`g_phys.c`'s `SV_RunThink` was missed outright. It kept `float thinktime` and
compared `ent->nextthink` -- an `int` frame count since `g_local.h` -- against
`level.time`, so **every think in the mod fired ten times late**: doors, plats,
item respawns, trigger delays, the whole match state machine. Measured with a
breakpoint: an item scheduled for `level.framenum + 2` fired on frame 20.
Q2PRO's own Ground Zero pack had the identical defect, in the identical
function, from the identical replay; `doc/mission-packs.md` there records it.

Six more sites were converted on one side only. Each is restored to the form
baseq2 has for the same expression:

* `Cmd_Kill_f` tested `(level.time - respawn_framenum) < 5`. The difference is
  always negative once the frame counter has run for a second, so **`kill` was
  refused for good** outside a live match.
* `target_lightramp_think` computed its lightstyle character *and* its loop
  condition from `(level.time - timestamp) / FRAMETIME`, so the character was
  garbage and the think never terminated.
* `misc_viper_bomb_prethink` scaled the bomb's velocity by
  `timestamp - level.time`.
* `Weapon_HandGrenade` derived both the fuse and the throw speed from
  `grenade_framenum - level.time`.
* `ClientThink`'s post-respawn reset tested
  `respawn_framenum + 0.2f < level.time`, which is never true.

These are masked by `SV_RunThink` in the *opposite* direction, so fixing either
half alone moves the breakage rather than removing it. They land together.

Two checks find the class. Cross-unit mixing: for every line mentioning
`level.time`, look for an `int`-declared timer field on the same line. Lost
scale: grep for `level.framenum` next to a floating-point literal with no
`* BASE_FRAMERATE`. Neither catches a `SV_RunThink` written wholly in the wrong
unit, and only one thing does -- **run a level and wait**. Break on a think and
print `level.framenum`; the frame it fires on must be the frame it was
scheduled for.

**Three more, found the same way.** `bl_main.c` called `abs()` on a `vec3_t`
element to build the bots' view-relative `upmove`; `abs()` takes an `int`, so
any magnitude below 1 truncated to zero and **bots could never swim up or
down**. `p_menu.c`'s menu handle is a libc allocation hanging off `gclient_t`
outside `pers`, and nothing closed it on `ClientDisconnect` while
`PutClientInServer` memsets the part of the struct it lives in -- so it leaked
on every disconnect and every spawn, including the spawn every client gets on a
level change. And `g_local.h` declared `OSP_showMOTD`, `OSP_showParams` and
`OSP_showHighScores` as `()` rather than with prototypes, which switched off
argument checking: the first two are called with no argument where the
definition takes an `edict_t *`, and the third is called *with* one where the
definition takes none. Harmless only because no body uses the parameter, and a
hard error under C23. All three are `(void)` now, at the declaration, the
definition and the call.

**The bot network message had no bound at all.** `bl_redirgi.c` redirects the
game import table so that a message the game writes for a bot is assembled in
the SDK's own `bot_networkmessage_t` instead of the engine's, and not one of the
six primitive writers checked `writebyte` against the 2048-byte buffer it indexes
-- `Bot_WriteString` was a bare `strcpy` into it. Every other writer
(`Bot_WritePosition`, `Bot_WriteDir`, `Bot_WriteAngle`) funnels through those
six, so bounding them bounds the lot.

The reachable path is not a single oversized write, it is accumulation: the
buffer holds one whole message and is cleared only when `Bot_multicast` or
`Bot_unicast` flushes it, so any game path that writes bytes and then returns
without multicasting leaves `writebyte` where it was, and it climbs across
frames. A single `gi.WriteString` of a scoreboard page is over 1400 bytes on its
own. Each writer now asks for its space first and drops the write if it does not
fit, the message is marked overflowed, and `BotWriteMessage` refuses to send an
overflowed one -- half a message desyncs the receiver's parser, which is
precisely the behaviour the two detection routines above were removed for doing
on purpose. The warning is printed once per message rather than once per write.
`ReadByte`/`ReadShort` are bounded by `writebyte` too, so `Bot_multicast`'s
header parse returns -1 on a short message rather than whatever the tail of the
buffer held. Verified by driving the writers past the end under a debugger: 600
`Bot_WriteLong` calls stop at 2048 with the byte after the buffer untouched, 200
33-byte `Bot_WriteString` calls stop at 2046, and a clean message written after
the next `BotClearMessage` still flushes.

**Hardening.** The Makefile's `-fno-stack-protector -D_FORTIFY_SOURCE=0` is
gone; the release build is `-D_FORTIFY_SOURCE=2 -fstack-protector-strong`. That
was only possible once every unbounded copy into a fixed buffer had become a
bounded one, which is what most of the list above is.

**What is not fixed.** Two things in that review are design decisions rather
than defects, and changing them would remove documented behaviour rather than
fix it:

* The server still stuffs `cmd _is_referee $ref_status $ref_passwd` to every
  client, so referee auto-login still crosses the network in cleartext and any
  server can collect the password its visitors use elsewhere. The two concrete
  defects in that path are fixed; the mechanism itself is `referee_enable`'s
  documented behaviour. Set `referee_enable 0` if that matters to you.
* `client_botdetect`'s speed check asks the client to report its own
  `timescale` and believes the answer, so it detects nothing and only accrues
  strikes against honest players who left `timescale` above 1 in a config. It
  no longer sends a corrupt protocol payload when it fires, but it is still
  security theatre.

What is checked
---------------

* All 40 baseq2 item-list entries match Q2PRO's field for field; tourney's five
  runes and two dummy flag items are the only additions, and no baseq2 item is
  missing.
* All 108 spawn classnames survive, and all of tourney's client-command strings
  except `_ngws_client_id` — 137 of the original 138. Of the cvars, 17 are gone
  with the NetGames USA logging and four are new (`statsfile`, `statsname`,
  `stats_logchat`, `stats_logallpickups`); everything else survives.
* `g_ptrs.c` regenerates byte-identical from Q2PRO's own `genptr.py` over this
  tree.
* The JSON stats log round-trips: every record `osp_stats.c` can write parses
  as JSON, including player, team and map names carrying quotes, backslashes
  and high-bit "green" bytes.
* tourney adds five entity spawn keys over vanilla (`botlib`, `name`, `skin`,
  `charfile`, `charname`); all five are in `g_spawn.c`'s `temp_fields[]`, where
  Q2PRO moved that table. Its 26-entry relocatable-pointer set is covered by the
  descriptor tables, `client` included — Q2PRO rebuilds `ent->client` from the
  edict index in `ReadLevel` rather than saving it, exactly as baseq2 does.
* Every function the reconstruction defined still exists, except the
  `q_shared.c` math and byte-order helpers (now the engine's), the old savegame
  reader/writer (rewritten), and `G_TouchSolids`/`PrintPmove`/`CheckBlock`,
  which were dead in the original and which Q2PRO removed.
* Each auto-resolved deletion of a region tourney had gutted was logged and
  reviewed; the 39 of them are the monster helpers, `Cmd_PlayerList_f`, the
  baseq2 scoreboard and the coop key-stripping loop.

Play-testing on two engines
---------------------------

`tools/playtest.sh` drives a real dedicated server of **both** families with
headless clients on the wire, and asserts on what those clients and the server
console actually do. `make API=old` is what makes the second family possible:
it builds against the classic game ABI — `GAME_API_VERSION` 3, `gclient_old_t`,
`pmove_old_t` — which is what Yamagi Quake II, r1q2 and id's own 3.20 dedicated
server load. Every source file already carried its `#if USE_NEW_GAME_API` branch
(`g_save.c`'s client field table and save version, `p_client.c`'s `PM_trace`
signature, `g_local.h`'s `PM_TIME_SHIFT`); the only thing missing was a way to
ask for it. The two builds land in separate directories so both can exist at
once.

**Running both is not belt and braces — the same defect presents differently.**

* A `map` command issued while a game is running is **ignored** by Q2PRO on a
  dedicated server, because `sv_allow_map` defaults to 0 there and
  `should_really_restart()` returns -1. On Yamagi the same command is
  **honoured, as a full server restart**: the game library is torn down and
  re-initialised and every connected player is dropped. Measured both ways —
  445 ignored re-issues and a wedged intermission on Q2PRO, an empty client
  list in `status` on Yamagi. `gamemap` is the command that changes level
  without disturbing anybody, and is what `ExitLevel()` has always used.
* The rune cache going stale across a configuration change is **masked** on the
  old engines, for the same reason: the full restart re-runs `InitGame` and
  recomputes the cache as a side effect. A row that ran only against Yamagi
  would have called it fixed.
* A cvar re-obtained with `CVAR_NOSET` stays write-protected for the life of
  the process on **both** — `Cvar_Get` ORs new flags onto an existing cvar and
  never clears one, in Q2PRO and Yamagi alike.

Two things the harness itself needed before a client could exercise any of it
against a vanilla-protocol server, both fixed in `libq2` rather than worked
around here:

* **The spawn handshake.** `cmd <rest>` in a stufftext means "forward `<rest>`
  to the server", and a vanilla server's whole spawn sequence is built out of
  it — `cmd configstrings <spawncount> 0`, then `cmd baselines`, and only then
  `precache`. Q2PRO short-circuits that and stuffs `precache` straight away, so
  a client written against it stalls for ever on the older engines.
* **The move checksum.** A vanilla server recomputes
  `COM_BlockSequenceCRCByte` over each `clc_move` block and **silently ignores
  the rest of the packet** when it disagrees. Q2PRO dropped that check, so a
  client with a placeholder byte works there and is simply never moved by
  Yamagi: it connects, it spawns, it receives frames, and every command it
  sends is discarded — which is indistinguishable from a game library that
  ignores input.

Warnings
--------

Compiled with `-Wall -Wextra` plus Q2PRO's own warning set, the original tree
produces 663 warnings and this one produces 515. No category is above its
original count.

What is gone: 111 pointer-to-int casts, 16 non-exhaustive switches, 7 ignored
return values, and the uninitialised-use reports. What was found and fixed
along the way, all of it exposed by Q2PRO's `q_printf` annotations on the game
import table or by its const-ification:

* six places passing a runtime string as a format — `gi.centerprintf(ent,
  message)` and friends — each a format-string hole
* `"\"%s\" has already been invited.\n"` in `osp_teams.c` with no argument at
  all for the `%s`
* four `%d` conversions fed a pointer difference or an `unsigned long`
* `PrecacheItem` still parsing a space-separated string after the item table had
  moved to precache arrays, which would have read the array as text

What remains is pre-existing tourney code the port does not touch: 335 old-style
`foo()` prototypes and a scattering of dead locals.

The bug and security work on this branch moved that again. Measured with plain
`-Wall -Wextra` over every `.c` file, the branch produced 380 warnings before it
and 330 after. What went: every `sprintf` overflow and `strncpy` truncation
report in tourney's own code, both pointer/int casts, seventeen implicit
function declarations (the `bl_*` headers are included where their functions
are called now), a dozen dead locals, three dead labels and eight `abs()` calls
on a float. What is left is 202 unused parameters, 102 signed/unsigned
comparisons and 17 missing field initialisers, none of them in code this branch
changes.

**The Makefile builds with `-Wall` now, and the tree is clean under it on both
gcc and clang.** It used to build with `-w`, and that is how the timer-unit
defects below went unmeasured for a whole audit: `-w` silences the compiler
about code nobody is reading either. The residual `-Wall` reports that stood in
the way are gone with it -- the four set-but-unused locals in vanilla
`g_items.c`/`g_weapon.c` (deleted, with a note where each one was, since this
branch is not address-matched), the two `-Wpointer-sign` and the `#endif` label
in the Gladiator SDK, `SelectCoopSpawnPoint` and two invented-name statics
(tagged `q_unused` like the rest of the dead-but-kept code) -- and enabling it
immediately found a real one: `SpawnEntities` saved and restored
`edict_t::osp_e3b0` with `strncpy(dst, src, 127)` into an 80-byte field, 48
bytes past its end, on every level load. That is the same field and the same
mistake the `OSP_defaultTeam` entry above records, at a second site the audit
missed. All three save/restore pairs take their length from the field now.

`-Wextra` is still not gated on: it reports the 335 old-style `foo()`
prototypes tourney's own code is written in, which is a rewrite rather than a
fix.

Building
--------

Unchanged from the reconstruction:

    make                # native debug + release
    make build_release  # release only

Output is `game<cpu>.so`, which is what Q2PRO looks for. `config.h` is Q2PRO's
build configuration for a standalone game library and `shared/` holds the engine
headers the game links against; both are vendored verbatim so the ABI matches
whatever engine loads the library.

The Windows cross builds and the two `asm_matching/` oracles are not wired up on
this branch. They belong to `main`, where they still mean something.

Security
--------

The reconstruction deliberately keeps tourney's original bugs, including its
security holes. This branch does not — see **Bugs and security fixes** above for
what was found and what was done about it. Q2PRO's fixes to the shared code came
across with everything else, tourney's own string handling has now been audited
end to end, and the Makefile builds with `_FORTIFY_SOURCE` and the stack
protector on rather than off.

`docs/SECURITY_REVIEW.md` on `main` still describes the reconstruction
accurately, and is worth reading for context; every finding in it that is a
defect rather than a design decision is fixed here, and the two design decisions
it lists that are not are called out above.

That audit was source review. Since then the tree has been run on dedicated servers
of Q2PRO and Yamagi Quake II, with headless clients that did what the lists above
describe, with the Gladiator bots, with Q2PRO's own client, and built with
`-fsanitize=undefined` and `-fsanitize=address`. Most of the newer entries were seen to
go wrong there first, and are fixed there now. It has **not** been on a public server with people on it.
Treat it as materially safer than the reconstruction rather than as proven.
Known-unchanged: the vanilla files keep their original behaviour except where
Q2PRO changed them, and `shared_shared.c` is vendored verbatim.
