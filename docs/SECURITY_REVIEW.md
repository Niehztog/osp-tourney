# Security review — OSP Tourney DM (q2pro-enhancements branch)

This is the **hardened, playable** branch. Unlike `master` — the byte-exact
reconstruction, whose own `docs/SECURITY_REVIEW.md` catalogues the original
mod's defects and must reproduce every one of them for byte-identity with the
shipped 1999–2000 binaries — this branch is meant to run against untrusted
players, so those defects are fixed here rather than preserved.

Build posture: `-Wall -D_FORTIFY_SOURCE=2 -fstack-protector-strong`, and every
unbounded copy into a fixed buffer has been converted to a bounded
`Q_strlcpy` / `Q_snprintf`.

---

## Fixed on this branch

### Remote console-command injection into clients via team skin / name

`OSP_teamskin_cmd`, `OSP_teamname_cmd` and `OSP_defaultteam_cmd` build a client
console command from a player-controlled token and deliver it to the *other*
clients on the team through `svc_stufftext`:

```c
Q_snprintf(stuff, sizeof(stuff), "skin %s; set default_teamskin %s\n",
           teams[teamidx].skin, teams[teamidx].skin);   /* -> every teammate */
```

A `svc_stufftext` payload is executed on the receiving client as a **console
command line**, where `;` and a newline separate commands, `"` delimits
arguments and `$` triggers macro expansion. So a value such as

```
teamskin "x;quit"
```

injected arbitrary console commands into every teammate's client — and, because
the tainted `teams[].skin` is re-emitted to each player who joins the team
afterwards, into late joiners too. Reachable by any team member during warmup;
the `team_name` / `team_skin` defaults a client sends via `_default_team_info`
reach the same fields. This was distinct from (and not mitigated by) the buffer
bounding above: `Q_snprintf` stops the overflow but does nothing about a `;`
inside the value.

**Fix.** `OSP_stripStuffChars()` (`osp_teams.c`) removes command separators,
quoting, control bytes (incl. `\n`/`\r`) and the macro char `$` from untrusted
text at the five points it first enters `teams[].skin` / `teams[].netname`:

- `OSP_teamskin_cmd` — the `gi.argv(1)` skin,
- `OSP_teamname_cmd` — folded into the existing name filter,
- `OSP_defaultteam_cmd` — the `_default_team_info` cvars (`osp_e3a0`/`osp_e3b0`),
- `OSP_1v1Team` — a 1v1 slot taking the name of the duellist who joins it,
- `ClientUserinfoChanged` — the same slot following that duellist's rename.

For the last two the character that matters is `$`: `Info_Validate` already
refuses `;`, `"` and control bytes in a player name. A slot name also outlives
the duel. Joining the slot by name copies it to the player's own default team
name (`osp_e3a0`), which is kept across a map change and names a team in team
play, where every player who joins that team has it stuffed.

Sanitizing at the source covers all six downstream stufftext sites at once
(`skin %s`, `set default_teamname/teamskin %s`, and the per-join re-emission).
Forward slash is preserved on purpose — it is legitimate in a skin path
(`male/grunt`). Non-team stufftext sites were checked and interpolate only
server cvars or fixed tables (`sndcmd`, `intermission_command`), or are
`svc_layout` rather than commands (`g_chase`), or already strip `;` (the demo
`record` path).

### Memory safety, format strings, authentication

The reconstruction-era catalogue (see `master`'s `docs/SECURITY_REVIEW.md`) is
otherwise addressed on this branch:

- Every unbounded `strcpy` / `sprintf` / unterminated `strncpy` is now a bounded
  `Q_strlcpy` / `Q_snprintf` with `sizeof` (the `OSP_kickplayer_cmd`,
  `OSP_defaultteam_cmd`, `OSP_startDemos`, `OSP_teamskin_cmd`, `bl_spawn.c`
  bot-name, path-buffer and `read_player_entry` sites).
- Two such copies in the Gladiator SDK's files were open to every client: `teamhelp
  <150 characters>` and `checkpoint <150 characters>` overflowed the stack
  (`bl_cmd.c`). `talkto` with more than 18 words read past the end of
  `commandarguments[]` and sent what it found to another player. What a bot says, a
  bot's name, a line of a bot file and the messages in `Bot_cprintf`, `Bot_bprintf` and
  `Bot_centerprintf` had no limit either.
- Format-string sinks pass an explicit `"%s"` (`g_main.c`, `osp_maps.c`).
- Referee password checks use a full `strcmp`, not a prefix compare. A server with
  `referee_enable 1` and no `referee_password` crashed when somebody connected.
- Bot-count votes reject negative counts, and no count overflows: `vote addbots
  2147483647` hung the server.
- One client can no longer carry a vote alone by voting, leaving and voting again.
- One client could get everybody dropped from a server that is not Q2PRO, with a few
  hundred commands that everybody hears of. There is a limit for those now.
- A quick reconnect, with a shot still in the air, wrote in front of `p_acc[]`.
- On servers that are not Q2PRO a client could use commands before it was in the game,
  and begin again whenever it liked, which got it out of any fight.
- Bans by address never worked on a Yamagi Quake II server, and with IPv6 they were for
  everybody. An empty address banned everybody, too. With `player_ban 1` a ban let
  somebody in.
- Referee passwords could be tried out through the client's automatic login without a
  limit or a line in the log.
- Anybody could write lines of their own into the administrator's log, with a line break
  in a wrong password.
- A name that `players.txt` keeps for an address could be had from any other one: a client
  only had to say that it had that address, after it had connected.
- `OSP_playerAllow` matches addresses with the boundary-aware `OSP_addrMatch`
  (no `1.2.3.4` → `1.2.3.40` over-ban) and scans every client slot.
- A client that was kicked or banned, but did not disconnect as it was told to,
  could still use every command and get back into the game on servers that do not
  drop it themselves, like Yamagi Quake II. The game ignores it now, and has the
  server drop it after five seconds.
- Whoever connected and was given the place of a bot crashed the server. The bot moves
  to another place with everything it has now.
- Whoever lost their place to a bot while they were loading spoke and moved as that
  bot. Bots leave those places alone now.
- A shot could kill after its owner had left. Once a bot had been taken out, that ended
  a Yamagi Quake II server, because nobody was there to be told of the kill. In a team
  match the point was written past the end of `teams[]`. Neither happens now.
- The concealed userinfo-prefix "bot" auto-ban is removed; `bot_watch` gates on
  the real bot flags instead.
- The deliberately-malformed disconnect payload is now a clean `svc_disconnect`.
- `ClientUserinfoChanged` range-tests the team index before it renames a 1v1
  slot. A duellist without a team has index 2, and the rename wrote their name
  past the end of `teams[]`. The 1v1 queue could take a duellist's team away in
  the middle of a duel; it no longer does. A player who came back to a full
  team (`client_recover 1`) played on without one, and is an observer now.

---

## Known / accepted (design, not changed)

- **Passwords solicited over the wire.** The server still asks clients to expand
  and return `$ref_passwd` and `$ngWorldStats_password`
  (`cmd _is_referee ...`, `cmd _ngws_client_id ...`). This is inherent to the
  referee / ngWorldStats auto-login design; removing it would drop that feature.
- **Self-reported speed check.** `OSP_speedCheat_cmd` trusts the client's own
  `$timescale` reply. It is ineffective against a real cheat and only ever
  false-positives an honest config; left in place for behavioural fidelity.

For the full reconstruction-era catalogue, the byte-exactness framing and the
per-function oracle status, see `docs/SECURITY_REVIEW.md` on the `master`
branch.
