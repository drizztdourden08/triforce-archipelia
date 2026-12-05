# Archipelia tab: redesign to match SoH and RotP (I-61)

Status: design, not built. Owner report (I-61): the tab is oddly made; after Join you cannot go back; Local and LAN
must find what is on the network instead of asking for an address. He wants it done the way the two existing
Archipelia integrations do it. SoH (`X:/archipelia-soh`) is the model; RotP (`X:/relic-of-the-past`) agrees with it on
every point that matters here.

Paths below: `soh/` = `X:/archipelia-soh/soh/soh/Network/Archipelia/`, `rotp/` = `X:/relic-of-the-past/apps/desktop/`,
`proto/` = `X:/archipelia/packages/lobby-protocol/`, `srv/` = `X:/archipelia/packages/server/src/`, `ap/` =
`X:/kaeporalia/gpu/vk/archipelia/`.

---

## 1. How SoH and RotP structure the tab

### 1.1 Modes

There are two layers of mode, the same in both apps.

**Connection type: Lobby | Server.** SoH draws it alone on top of the page as a segmented control
(`soh/Gui/ArchipeliaMenu.cpp:39-51`, labels and tips at 42-43). Lobby = join an Archipelia lobby; Server = a plain
Archipelago server. Changing it disconnects (`ArchipeliaService::SetMode`). RotP has the same split as profile
randomizer modes `online` (Archipelago) and `archipelia` (`rotp/src/randomizer/rotp-randomizer/rotp-modes.constants.ts:6-9`).

**Where the lobby is: Local | LAN | Remote ("Lobby on"), then Detection: Auto | Manual.**

| Lobby on | Auto (default) | Manual |
| --- | --- | --- |
| Local | lists the lobbies of `localhost:<local port, 38290>`; no scan, nothing typed | Host (placeholder `localhost`, empty = localhost), Port, Lobby code |
| LAN | listens for the servers' UDP beacons, lists the lobbies of every compatible server heard | Host, Port, Lobby code |
| Remote | not allowed (nothing broadcasts across the internet) | Host, Port, Lobby code |

- SoH: `soh/Gui/LobbyConnectPanel.cpp:42-43` (the enums), `361-394` (the two rows), `114-117` (Remote forces Manual),
  `381-382` (the Auto segment disabled for Remote with the tip "use Manual"), `166-177` (the servers each mode browses),
  `258-281` (Manual: Host, Port 38290, Lobby code K7QM-4XT2), `443-446` (Local with an empty host joins localhost).
  CVars: `soh/Lobby/LobbyCVars.h:9-14` (address, location, connect mode, local port); default port 38290
  (`soh/Lobby/LobbyMessages.h:24`).
- RotP: `rotp/src/compounds/LobbySetup/LobbySetup.tsx:19-23` (Lobby on), `LobbySetup.constants.ts:10-23` (Local/LAN/Remote,
  Auto/Manual, `REMOTE_NEEDS_ADDRESS`), `sub-components/ConnectMode.tsx:10-14` (Auto disabled on Remote),
  `src/hooks/randomizer/lobby-setup/connect-mode-of.ts:4` (Remote is Manual), `browse-servers-of.ts:8-12` (Local browses
  `localhost:38290`, LAN the compatible servers heard), `lobby-draft.constants.ts` (`EMPTY_LOBBY_DRAFT`: Local + Auto;
  `BROWSE_REFRESH_MS` 5000, `CHECK_DEBOUNCE_MS` 400).

This matches the server side: an Archipelia server runs in network mode `lan`, `lan-and-internet` or `off`
(`srv/network/mode/network-mode.constants.ts:2-10`) and advertises only in the first two (`wants-discovery.ts:4`). A server
in `off` sends no beacon, which is why Local asks `localhost` directly rather than listening.

### 1.2 Screen flow (SoH state machine)

SoH is a wizard with a stepper (`soh/Gui/ArchipeliaMenu.cpp:23-24`):

- Lobby: **1 Options, 2 Join lobby, 3 Host approval, 4 Ready, 5 Playing**
- Server: **1 Options, 2 Connect, 3 Playing**

Which step shows (`ArchipeliaMenu.cpp:61-76`, `soh/Gui/PageSteps.h:163-170`, `PageSteps.cpp:194-200`):

- No session: the page's own pre-join step, Options or Join/Connect, picked by the Next and Back buttons or by clicking
  steps 1-2 of the stepper (`ArchipeliaMenu.cpp:99-104`: clickable mask `0x3` before a join, `0` in a session).
- In a session: the session decides. Lobby (`soh/Gui/LobbyPanel.cpp:217-234`): Joining/Uploading/Pending = 3, Ready = 4,
  Started = 4, or 5 once Archipelago is connected; a room kept from an earlier run counts. Server
  (`soh/Gui/ApServerPanel.cpp:185-194`): Connecting = 2 (the Connect step stays, with Disconnect), Connected = 3.
- A failed join is not a screen of its own: the page goes back to the Join step (`LobbyPanel.cpp:203-208`, on the edge
  into Failed), the stepper marks step 2 red (`ArchipeliaMenu.cpp:72-73`), and the action line says why.

Back and Leave, step by step:

| Where | What leaves it | Lands on |
| --- | --- | --- |
| 1 Options | `Next: Join lobby` / `Next: Connect` (`LobbyPanel.cpp:324-329`, `ApServerPanel.cpp:273-275`) | 2 |
| 2 Join / Connect (no session) | `Back` (`LobbyPanel.cpp:337-339`, `ApServerPanel.cpp:282-284`) | 1 |
| 2 Join | `Join lobby` (disabled with the missing item as its tooltip, `LobbyPanel.cpp:331-343`) | 3 |
| 3, 4, 5 lobby session, from the click on Join on | the one red `Leave lobby`: leaves the lobby AND closes the room's Archipelago connection, clears the log (`LobbyPanel.cpp:315-323`) | **2 Join lobby**, list showing |
| 2 Connecting / 3 Playing (server) | red `Disconnect` (`ApServerPanel.cpp:268-271`) | 2 Connect |
| join failed | nothing to press: the page is already on 2, with the error | 2 |

So in SoH "going back after Join" is always one press of `Leave lobby`, and it returns to the lobby list, not to the
start of the wizard.

### 1.3 Layout (SoH)

`soh/Gui/ArchipeliaMenu.cpp:78-133`:

1. Top: the connection type alone (Lobby | Server), then a full-width separator.
2. Left column: the stepper, only as wide as its labels.
3. Right column: the step's title (`TitleOf`, 27-37), a bordered container with the step's content, then the **action
   line**: the whole status at the left (wrapped, coloured), the buttons at the right (`soh/Gui/PageLayout.h:40-71`:
   Back left of the main button on step 2).

Step contents:

- Options: the Archipelago options (player YAML), with a link to the Randomizer tab (`soh/Gui/OptionsPanel.cpp:271-296`).
- Join lobby (`LobbyPanel.cpp:241-259`): Lobby on, Detection, Name rows; an inner container with the Auto list
  (`LobbyConnectPanel.cpp:160-254`: per-server lines for waiting/failed/empty servers at 196-204, the scan error in red at
  180-183, the empty hint at 187-190, a table Lobby/Server/Engine/Seats/Admission at 213-253, rows not joinable disabled,
  the pick followed across a token rotation by the lobby's name at 132-155) or the Manual fields; under it the lobby
  line from `lobby.info` (Checking / name, AP version, seats, admission, or the error; 285-309 and 465-473), a Seat select
  when the lobby holds free named seats (312-342), the saved seat note with `Forget saved seat` (`LobbyPanel.cpp:249-256`),
  and the log of the last join (257). What is missing is one sentence (`LobbyConnectPanel.cpp:483-491`).
- Host approval / Ready / Playing (`LobbyPanel.cpp:263-291`): server information, the Archipelago connection to the room,
  the bound save and seed lines, the player list, the progress log, the Hints/Console/Status window buttons; Playing adds
  the options read-only. The status header (`LobbyPanel.cpp:55-101`) says Joining / Uploading (n/m) / waiting for host
  approval / ready / room started, plus "reconnecting" and the other members' counts.
- Server Connect (`ApServerPanel.cpp:214-234`): Address, Password, Name, the client toggles (Death Link, ...).
  Server Playing (`237-256`).

### 1.4 RotP

RotP puts the same setup inside its profile wizard: the Archipelia connection step
(`rotp/src/views/Randomizer/sub-components/slots/ArchipeliaConnectionSlot.tsx:8-13`) draws `ArchipeliaFields`
(`rotp/src/views/DataManager/sub-components/profile-manager/ArchipeliaFields.tsx:12-46`) which draws `LobbySetup`:

- `LobbySetup.tsx:17-38`: Lobby on (Local | LAN | Remote) on top; the Connection section; the lobby line; Seat and Name.
- `sub-components/ConnectionSection.tsx:18-48`: a header with **Refresh** and the Auto | Manual control; Auto = the lobby
  rows plus a **network warning** with an Allow button when the firewall blocks discovery
  (`src/hooks/randomizer/lobby-setup/useNetworkAccess.ts:7-22`); Manual = address and lobby code.
- `sub-components/LobbyRows.tsx`: each row = lobby name, `address, n of m seats free[, closed]`, a pill with the
  Archipelago version (warning colour when the bundled build cannot run it); rows that cannot be joined are not clickable.
- After the join the profile exists; its detail page shows the lobby status line (waiting, approved, generating x%,
  open, refused, gone) and, when the lobby is over, `Change to local`
  (`profile-detail/ProfileLobbyStatus.tsx:12-39`, `profile-detail/lobby-status-line.ts:16-26`).

RotP differs from SoH only in shape (a desktop wizard and profiles); the modes, the Auto/Manual rule, the sources of the
Auto list and the lobby check are the same. We follow SoH's in-game page, plus RotP's Refresh action and its firewall
hint (as a line of text: we do not change the firewall).

---

## 2. LAN and local discovery

Spec: `proto/README.md:561-596`. "Discovery is a record, not a protocol"; two carriers of the same record:

- **DNS-SD over mDNS**: service `_archipelia._tcp`; SRV gives host and lobby port; TXT keys `name`, `id`, `proto`, `ap`,
  `open` (each at most 255 bytes) (`proto/README.md:565-579`).
- **UDP broadcast beacon** (the documented fallback, `proto/README.md:581-592`): a JSON datagram sent to the broadcast
  address of each local interface, to **UDP 38291**, **every 5 s**; a listener forgets a server after **15 s** of
  silence; at most **512 bytes**; the sender address of the datagram is the host:

  ```json
  { "app": "archipelia", "name": "Friday seed server", "id": "srv_4f2a9c", "protocol": 1, "ap": "0.6.8", "open": true, "port": 38290 }
  ```

  Other traffic on the port is told apart by `app`. A beacon is a hint; everything is verified through the protocol.
- **No relay** (`proto/README.md:594-596`): discovery works on one local network only. Hence Remote is Manual only.
- The server sends both (`srv/network/discovery/start-advertiser.ts:20-33`; the beacon:
  `start-beacon-sender.ts:6-17`, to every interface's broadcast address, once at start then every 5 s).

The record carries no lobby. The lobbies come from **`lobby.browse`** (`proto/README.md:126-159`, protocol 1.5): the first
message on a short WebSocket connection to the found `host:port`; the reply lists the shown lobbies (name, 43-char
`joinToken`, engine AP version, admission, joinable, seats free/total; at most 64). A join uses
`"lobby": {"joinToken": ...}` instead of the code. `lobby.browse` shares the `lobby.info` budget of 30 per minute per
address. A server older than 1.5 answers `bad-message`: the client falls back to asking for the code.

What each client listens to:

- **SoH**: the beacon only, no mDNS (`soh/Lobby/LobbyDiscovery.h:3-7`), on its own io thread; a continuous scan while
  the Join step is drawn (`LobbyConnectPanel.cpp:169-171`); `LobbyBrowser` asks `lobby.browse` of every server every 5 s
  while the page is drawn and stops 4 s after it is not.
- **RotP**: both, in Electron's main process (`rotp/electron/lan/create-lan-discovery.ts:15-17`): bonjour
  `find({type: _archipelia, protocol: tcp})` (`browse-mdns.ts:10-30`) and a `udp4` socket with `reuseAddr` bound to
  38291 (`listen-beacons.ts:6-23`, datagrams over 2048 bytes dropped). The scan runs while LAN + Auto is shown
  (`ArchipeliaFields.tsx:16`); Refresh restarts it (`useLanServers.ts:12-21`).
- **Ours already has SoH's beacon half**, ported: `ap/lobby/lobby_beacon.h:16-19` (port 38291, 512 bytes, 5 s, 15 s),
  `ap/lobby/lobby_discovery.cpp` (non-blocking Winsock UDP socket, `SO_REUSEADDR` at 71, bound to `INADDR_ANY:38291` at
  78, drained on the service thread; one entry per server id, the best address kept; `#else` stub at 79 returns false,
  so non-Windows reports an error and finds nothing), and SoH's `LobbyBrowser` (`ap/lobby/lobby_browser.h:45-67`:
  refresh 5 s, check debounce 400 ms, idle stop 4 s, `Check()` for `lobby.info`).

**Decision: keep the beacon only, as SoH.** The Archipelia server always sends it with mDNS, so the beacon finds every
server mDNS would. mDNS (Windows `DnsServiceBrowse`) can come later as a second source of the same `DiscoveredServer`
list if a network that drops broadcast shows up; it is not in this work. The missing pieces are not in the socket code
but around it: Local, the Auto/Manual choice, the list's per-server lines, the scan error, the `lobby.info` check and
the seats.

---

## 3. Our current tab

### 3.1 Flow and layout

- One flat list of tall rows on the left (`ap/ap_page_draw.cpp:34-45`, x -1740..290) and a side pane on the right for a
  problem, the console or the build log (`ap_page_draw.cpp:8-22`). No title, no step indicator, no status line (the
  status appears only as an Info row on the seed screens, `ap/ap_screen_seed.cpp:8`).
- Options (`ap/ap_screen_options.cpp:24-51`): `Connect through` Archipelia lobby / Archipelago server (28); in lobby mode
  **`Lobby address`** (30), Slot name, the Randomizer summary and link, DeathLink, Auto reconnect, `Find games`
  (43); in server mode Server, Slot, Password, Patch, `Build the seed`, `Connect`.
- `Find games` -> Browsing (`ap/ap_screen_join.cpp:8-18`): one Button row per lobby (`LAN  host  n players`), "No game
  found yet", a field **`Address or code`** (15), `Join` (16), `Back` (17).
- Join -> Joining (`Joining` + `Cancel`, 19-22) -> Waiting (`Leave`, 23-26) -> Ready (`Leave`, 27-30) -> Fetching /
  Building / Restart / Connecting / Linking / Failed (`ap/ap_screen_seed.cpp:6-36`) -> Playing (`ap/ap_screen_play.cpp:14-28`).

### 3.2 Why you cannot go back after Join

1. **Back never steps back on this page.** The menu sends Back (B, Esc, right click) to the page and then always leaves
   the tab for System: `gpu/vk/vk_menu.cpp:10818`
   (`if (press[5] && !editing) page = 0, cur_tab = TAB_SYSTEM`). `ap::page_tick` (`ap/ap_page.cpp:103-129`) never reads
   `press[5]` outside a text field, and there is no `page_back_taken()` as the Randomizer page has
   (`ap/rando/rando_page.h:12`, used at `vk_menu.cpp:10846`). The service keeps its stage, so opening the tab again shows
   the same Joining / Waiting screen.
2. **The Browsing screen's Back does nothing.** `JOIN_BACK` calls `browse(false)` (`ap/ap_screen_join.cpp:44`);
   `Core::browse` changes the stage only when `on` (`ap/ap_core.cpp:164-168`), and `pump_lobby` returns early once
   `lobby_active_` is false (`ap_core.cpp:123`), so the stage stays Browsing forever with an emptied list.
3. **Disconnect after a lobby started does not leave the lobby.** In Connecting the button is `disconnect()`
   (`ap/ap_screen_seed.cpp:45`), in Playing too (`ap/ap_screen_play.cpp:36`). `Core::disconnect`
   (`ap_core.cpp:156-162`) closes Archipelago but never calls `lobby_->leave()`, so the port stays `joined_`
   (`ap/lobby/lobby_port.cpp:167-176` never runs). The next `Find games` (`ap_core.cpp:164-167`) polls the old session
   again and `pump_lobby` (`ap_core.cpp:121-129`) puts the page back on "Fetching your patch file" of the old lobby.
4. **Leave goes to the start, not to the list.** `Core::leave` ends in `disconnect()` -> `Stage::Options`
   (`ap_core.cpp:174`, `161`): after leaving, the player must press `Find games` again; SoH lands on the Join step.
5. **A failed join is a dead-end screen.** It shows the seed screen's `Failed` case with one `Back`
   (`ap/ap_screen_seed.cpp:26-27`, `46`) that calls `leave()` and lands on Options. The error stays on Options too:
   `Core::fail` sets `v_.error` (`ap_core.cpp:19`) and only `start_connect` clears it (`ap_core.cpp:143`).

### 3.3 Why it asks for an address

1. Lobby mode's first screen asks for it: `add(s, Row::Field, "Lobby address", ...)` (`ap/ap_screen_options.cpp:30`), and
   the Browsing screen asks again (`Address or code`, `ap/ap_screen_join.cpp:15`).
2. There is no Local / LAN / Remote and no Auto / Manual: `ApSettings` has only `mode` and `lobby_url`
   (`ap/ap_service.h:11-12`). Nothing browses `localhost:38290`: the browsed servers are `lobby_url` plus the beacons
   heard (`ap/lobby/lobby_port.cpp:236-253`), so a server on this PC in network mode `off` is never listed.
3. A typed code with no address joins `lobby_url` (`lobby_port.cpp:129-131`).
4. The list hides what discovery knows: listings not `Ok` are skipped (`lobby_port.cpp:257-259`), so a server still
   answering or failing shows nothing; lobbies that cannot be joined are dropped instead of shown dim (261-263); `LobbyDiscovery::Error()` (port busy, firewall) is never read by the port; no
   `lobby.info` check, no seats, no engine version, and "players" is `total - free` (`lobby_port.cpp:268`).
5. The scan runs only between `Find games` and Back (`lobby_port.cpp:111-122`), not while the Join step is on screen.

---

## 4. Design

### 4.1 State machine

The page keeps one value of its own, `pre_join` (Options or Join), as SoH's `PageSteps`. Everything else is read from
`ApView` each tick. `Stage::Browsing` is removed: browsing is a background activity of the Join step, not a stage.

Steps: Lobby `1 Options, 2 Join lobby, 3 Host approval, 4 Ready, 5 Playing`; Server `1 Options, 2 Connect, 3 Playing`.

`step_of(v, pre_join)` (new `ap/ap_steps.cpp`):

| Mode | ApView | Step | In session | Failed mark |
| --- | --- | --- | --- | --- |
| both | `stage == Options` and not `in_lobby` | `pre_join` | no | step 2 when `join_failed` (lobby) |
| Lobby | `Joining`, `Waiting` | 3 | yes | |
| Lobby | `Ready`, `Fetching`, `Building`, `Restart`, `Connecting` | 4 | yes | |
| Lobby | `Linking`, `Playing` | 5 | yes | |
| Lobby | `Failed` and `in_lobby` (build failed, the room refused) | 4 | yes | 4 |
| Server | `Connecting` | 2 | yes | |
| Server | `Failed` | 2 | no | 2 |
| Server | `Building`, `Restart`, `Linking`, `Playing` | 3 | yes | |

Transitions and Back:

| Step | Confirm on the action | Back (B / Esc / right click) |
| --- | --- | --- |
| 1 Options | `Next: Join lobby` / `Next: Connect`: `pre_join = Join` | not taken: the menu leaves the tab (as today) |
| 2 Join (no session) | `Join lobby`: `join_lobby(target)`; `Back` button: `pre_join = Options` | taken: `pre_join = Options` |
| 2 Connect (no session) | `Connect`: `connect()`; `Back`: `pre_join = Options` | taken: `pre_join = Options` |
| 3 while `Joining` (before welcome) | `Cancel`: `cancel_join()` (detach: no `leave`, the saved seat stays), `pre_join = Join` | taken: same as Cancel |
| 3, 4, 5 lobby otherwise | `Leave lobby` (red): `leave()`, `pre_join = Join` | not taken: leaves the tab, the session goes on |
| 2 Connecting / 3 server | `Disconnect` (red): `disconnect()`, `pre_join = Connect` | not taken |
| a text field | Done keeps / Back drops the text | taken |

On the edge into `join_failed` the page sets `pre_join = Join` (SoH `LobbyPanel.cpp:203-208`). Entering step 2 in lobby
mode calls `browse(true)`, leaving it `browse(false)`. The connection type row is locked (dim) in a session. Steps 1-2 of
the stepper are clickable with the mouse before a join only.

Service side (`ap_core.cpp`):

- `browse(on)`: only starts or stops browsing; no stage change. While on, every tick fills `v.lobbies`, `v.servers`,
  `v.scan_error`, `v.check` whatever the stage.
- `join_lobby(t)`: clears `join_failed` and `error`, keeps the target, then the current `try_join` path (the Randomizer
  settings string first).
- The port reports `joined` (a session runs, not failed). Only then does `pump_lobby` set the stage from the report.
- A report with `Failed`: `v.stage = Options`, `v.join_failed = true`, `v.error = lobby_error_text(...)`, session polling
  stops. Cleared by the next `join_lobby`, `leave`, or a settings change.
- `leave()`: `lobby_->leave()`, closes Archipelago (the old `disconnect` body), `in_lobby = false`, clears `error` and
  `join_failed`, stage `Options`. Used by Leave lobby in every lobby step (Cancel and Back while Joining use `cancel_join()`: `lobby_->detach()`, no `leave`), including Fetching, Connecting and
  Playing (fixes 3.2.3).
- `v.in_lobby`: the port is joined, or the room it started is still connected (set at `take_started`, cleared by
  `leave`).
- `disconnect()` stays for server mode only.
- The restart's resume keeps `join(url_or_code)` (`ap_core.cpp:49-57`).

### 4.2 Interfaces (all tasks code against these, verbatim)

`ap/ap_service.h` (Task A):

```cpp
enum class Mode { Lobby, Server };
enum class LobbyWhere { Local, Lan, Remote };
enum class LobbyDetect { Auto, Manual };      // Remote is always Manual
enum class Stage { Unavailable, Options, Joining, Waiting, Ready, Fetching, Building, Restart,
                   Connecting, Linking, Playing, Failed };   // (Browsing removed)
struct LobbyRow {                 // one lobby of the Auto list
    std::string name, server, server_name, token;   // server: host:port browsed; token: the joinToken (never drawn)
    std::string engine_ap, admission;               // admission: "open" or "host-approval"
    int seats_free = 0, seats_total = 0; bool joinable = false;
};
struct ServerLine {               // a browsed server that has no lobby row to show
    enum class State { Waiting, Failed, Empty } state = State::Waiting;
    std::string title, text;      // title: server name or address; text: the failure sentence (Failed)
};
struct LobbyCheckView {           // lobby.info of the target
    enum class State { Idle, Checking, Ok, Failed } state = State::Idle;
    std::string name, engine_ap, admission, error;
    int seats_free = 0, seats_total = 0; bool joinable = false;
    std::vector<std::string> free_seats;            // the named seats still free
};
struct LobbyTarget { std::string address, code, token, label, seat; };   // code (Manual) or token (Auto), never both
struct ApSettings { Mode mode = Mode::Lobby; LobbyWhere lobby_where = LobbyWhere::Local;
                    LobbyDetect lobby_detect = LobbyDetect::Auto;
                    std::string server, slot = "Link", password, lobby_url, lobby_code, preset, settings_string;
                    int local_port = 38290; bool deathlink = false, auto_connect = true; };
// lobby_url is now the Manual address (host[:port]); lobby_code the Manual code
// ApView gains:
//   std::vector<ServerLine> servers; std::string scan_error; bool scanning = false;
//   LobbyCheckView check; bool saved_seat = false; bool in_lobby = false; bool join_failed = false;
//   (lobbies is std::vector<LobbyRow> of the new shape)
void browse(bool on);
void target(const LobbyTarget& t);        // the lobby picked or typed: lobby.info (debounced), seats, saved seat
void join_lobby(const LobbyTarget& t);
void join(const std::string& url_or_code);   // kept: the restart's resume
void forget_seat();
void leave();                               // leaves the lobby and closes the room's Archipelago connection
```

`ap/ap_settings.cpp` keys: `lobby_where=local|lan|remote`, `lobby_detect=auto|manual`, `lobby_code=`, `local_port=`;
unknown or missing values keep the defaults; an existing `lobby_url` is kept as the Manual address.

`ap/lobby/lobby_sources.h` (Task B):

```cpp
namespace Archipelia::Lobby {
enum class Where { Local, Lan, Remote };
enum class Detect { Auto, Manual };
Detect EffectiveDetect(Where where, Detect detect);                 // Remote -> Manual
struct SourcePlan { std::vector<std::string> servers; bool scan = false; };
// Local+Auto: {"localhost:<localPort>"}, no scan. Lan+Auto: the compatible heard servers' addresses, scan.
// Manual (or Remote): no servers, no scan.
SourcePlan PlanSources(Where where, Detect detect, int localPort, const std::vector<DiscoveredServer>& heard);
// The Manual address to join: Local with an empty host -> "localhost" (+ ":port" when given). Else the text trimmed.
std::string ManualAddress(Where where, const std::string& typed);
}
```

`ap/lobby/lobby_rows.h` (Task B):

```cpp
namespace Archipelia::Lobby {
struct ListRow { std::string name, server, serverName, token, engineAp, admission;
                 int seatsFree = 0, seatsTotal = 0; bool joinable = false; };
struct ListLine { enum class State { Waiting, Failed, Empty } state; std::string title; Problem failure; };
struct ListView { std::vector<ListRow> rows; std::vector<ListLine> lines; };
ListView MakeList(const std::vector<ServerListing>& listings);       // every listing: rows, or one line
// The token of the picked lobby now: the same token if still listed, else the token of the same-named lobby on the same
// server (a rotation), else empty (the pick is gone).
std::string FollowPick(const std::vector<ServerListing>& listings, const std::string& server,
                       const std::string& token, const std::string& name);
}
```

`ap/ap_lobby_port.h` (Task A): `LobbyReport` gains `bool joined; std::vector<ServerLine> servers; std::string scan_error;
bool scanning; LobbyCheckView check; bool saved_seat;`. `LobbyPort` gains `target(const LobbyTarget&)`,
`join_target(const LobbyTarget&)`, `forget_seat()`; `browse(bool)` and `join(string)` stay. The port builds its plan from
`settings_` every `poll()` (so a change of Lobby on / Detection applies at once), starts and stops
`LobbyDiscovery::Start(true)` / `Stop()` from `plan.scan`, sets `LobbyBrowser::SetServers(plan.servers)`, maps
`MakeList` to `LobbyRow`/`ServerLine` (failure text through `lobby_error_text(ToErrorInfo(...))`), reads
`LobbyDiscovery::Error()` into `scan_error`, calls `LobbyBrowser::Check()` for the target, sets `JoinRequest.seat` from
the target, and answers `saved_seat` with `LobbyMode::HasSavedSeat`. `forget_seat()` = `LobbyMode::Leave()` with no
session (`ap/lobby/lobby_mode.h:48-49`).

`ap/ap_screens.h` (Task C) declares what Task D implements:

```cpp
void join_rows(State& s, const ApView& v);                 // step 2, lobby (ap_screen_join.cpp)
void join_act(State& s, const ApView& v, int id, int dir);
void join_done(State& s, const ApView& v);
bool join_ready(const State& s, const ApView& v, std::string& missing);   // Join lobby enabled; else one sentence
void join_go(State& s, const ApView& v);                    // the Join lobby action
void lobby_rows(State& s, const ApView& v, int step);       // steps 3-5 content (ap_screen_lobby.cpp)
void lobby_act(State& s, const ApView& v, int id, int dir);
```

Row ids by hundreds (the page dispatches by `id / 100`): 1xx Options and the connection row (C), 2xx Join lobby (D,
`ap/ap_lobby_ids.h`), 3xx seed sub-stages (C), 4xx Playing (C), 5xx lobby session (D, `ap_lobby_ids.h`), 6xx the action
line (C: `ACT_NEXT, ACT_BACK, ACT_JOIN, ACT_CONNECT, ACT_CANCEL, ACT_LEAVE, ACT_DISCONNECT`), 7xx server Connect (C).
`Row` (`ap/ap_row_draw.h`, Task C) gains `enum Place { List, Top, Action } place = List;` (the Randomizer page keeps the
default).

### 4.3 Layout (our ui, controller first)

```
 banner + tab strip
 ┌───────────────────────────────────────────────────────────────────────────────────────────┐
 │ Connection        ◀ Archipelia lobby ▶                     (Top row, dim in a session)    │
 ├──────────────┬────────────────────────────────────────────────────────────────────────────┤
 │ ● 1 Options  │  Join a lobby                                          (step title)        │
 │ ● 2 Join     │  Lobby on      ◀ LAN ▶              │  side pane (when it has lines):      │
 │ ○ 3 Approval │  Detection     ◀ Auto ▶             │  the lobby picked: name, AP 0.6.8,   │
 │ ○ 4 Ready    │  Name          Link                 │  12 of 16 seats, host approval       │
 │ ○ 5 Playing  │  Friday seed   Friday srv · 0.6.8 · 12/16 · approval   ✓                     │
 │              │  Kids seed     Friday srv · 0.6.8 · 3/4 · open                               │
 │              │  Other srv: looking for lobbies...                                          │
 │              │  Seat          ◀ Any free seat ▶                                            │
 ├──────────────┴────────────────────────────────────────────────────────────────────────────┤
 │ Pick a lobby from the list.        (status, coloured, wrapped)        [ Back ] [ Join lobby ] │
 └───────────────────────────────────────────────────────────────────────────────────────────┘
 prompt bar: Choose · Change · Previous · Next · Select · Category · Back · Scroll (each while it acts, I-76)
```

- Stepper column x -1740..-1180 (`ap_stepper_draw.cpp`): one line per step, a numbered disc (done: gold, current:
  highlighted, failed: red, later: soft), the label. Steps 1-2 are mouse targets before a join.
- Content x -1120..560 (rows, the existing `draw_row`, row height cut to `lu 96` so a list of lobbies fits), side pane
  600..1800 when it has lines (the existing `draw_side`).
- Action line above the prompt bar: the status at the left (`v.status`, `v.error` in red, the missing sentence), the
  Action rows at the right, side by side, drawn as `ui::button`. Up/Down walk the List rows then the Action rows in
  order; Left/Right move between Action rows when the cursor is on one.
- Step contents:
  - 1 Options (both modes): the Randomizer summary and `Open Randomizer tab`, DeathLink, Auto reconnect.
    Action `Next: Join lobby` / `Next: Connect`.
  - 2 Join lobby: Lobby on, Detection (dim and held at Manual on Remote), Name; Auto: the server lines (waiting /
    failed / no lobby), the scan error in red, the lobby rows (Button rows, `on` = picked, `dim` = not joinable; value
    `server · AP x · free/total · open|host approval`), or "No Archipelia server heard on this network yet. Is the
    server running here? Windows may ask to let the game use the network. Or use Manual." (Local: "No Archipelia
    server answers on this computer (port 38290)."); a `Refresh` button (LAN: restarts the scan). Manual: Host
    (placeholder localhost on Local), Port (38290), Lobby code (shown normalised, K7QM-4XT2). Then the lobby line
    (Checking / name, AP, seats, admission in green, or the error in red), Seat (Cycle over "Any free seat" and the
    free seats, only when there are some), the saved seat note and `Forget saved seat`. Actions `Back`, `Join lobby`
    (dim until `join_ready`).
  - 2 Connect (server): Address (placeholder archipelago.gg:38281), Password, Name, Patch, `Build the seed`, the client
    toggles. Actions `Back`, `Connect`; while Connecting, `Disconnect`.
  - 3-5 lobby: Info rows Server / Lobby / Name / Room, the status lines (joining, uploading n/m, waiting for the host's
    approval, ready, generating, room started, reconnecting), the seed sub-stage rows (`Restart now`, `Keep the progress`
    / `Start fresh`), on 5 the Playing rows (Pause, DeathLink, Say, Skip). Side pane: console, hints, build log.
    Action `Cancel` while Joining, else `Leave lobby`.
  - 3 server: the Playing rows; seed sub-stage rows when building or linking. Action `Disconnect`.

### 4.4 Files

| File | Task | Change |
| --- | --- | --- |
| `ap/ap_service.h`, `ap/ap_service.cpp` | A | the interface of 4.2; new commands posted to the queue |
| `ap/ap_settings.h`, `ap/ap_settings.cpp` | A | the new keys |
| `ap/ap_core.h`, `ap/ap_core.cpp`, `ap/ap_core_events.cpp` | A | 4.1 service side; Browsing gone; leave/join_failed/in_lobby |
| `ap/ap_lobby_port.h`, `ap/lobby/lobby_port.cpp` | A | report, target, join_target, forget_seat, plan per poll; if it passes 200 lines, split the row/report mapping into `ap/lobby/lobby_port_report.cpp` |
| `ap/lobby/lobby_sources.h/.cpp` (new) | B | 4.2 |
| `ap/lobby/lobby_rows.h/.cpp` (new) | B | 4.2 |
| `tests/archipelia/lobby_test.cpp`, `tests/test_archipelia_lobby.py` (SOURCES) | B | cases for the two new pure files |
| `ap/ap_steps.h/.cpp` (new) | C | `step_of`, step labels and titles, `pre_join` |
| `ap/ap_stepper_draw.h/.cpp` (new) | C | the stepper column and its mouse rects |
| `ap/ap_action.cpp` (new) | C | the action rows per step and what they do (6xx) |
| `ap/ap_screen_connect.cpp` (new) | C | server Connect step (7xx), moved out of Options |
| `ap/ap_screens.h`, `ap/ap_page.h`, `ap/ap_page.cpp`, `ap/ap_page_draw.cpp` | C | State (`pre_join`, `back_taken`), dispatch, Back, layout of 4.3, `page_back_taken()` |
| `ap/ap_row_draw.h/.cpp` | C | `Row::place` |
| `ap/ap_screen_options.cpp`, `ap/ap_screen_seed.cpp`, `ap/ap_screen_play.cpp` | C | contents per 4.3; no Back/Leave buttons inside them (the action line has them) |
| `gpu/vk/vk_menu.cpp:10818` | C | `if (press[5] && !editing && !ap::page_back_taken())` |
| `ap/ap_lobby_ids.h` (new) | D | 2xx and 5xx ids |
| `ap/ap_join_draft.h/.cpp` (new) | D | the page's draft: pick (server, token, name), seat, Manual host and port text; `LobbyTarget` built from it and the settings |
| `ap/ap_screen_join.cpp` (rewrite) | D | Join lobby rows and acts: Lobby on, Detection, Name, then Auto or Manual, lobby line, seat, saved seat |
| `ap/ap_join_list.cpp` (new) | D | the Auto rows (server lines, lobby rows, empty hint, Refresh) |
| `ap/ap_join_manual.cpp` (new) | D | Host, Port, Code fields |
| `ap/ap_screen_lobby.cpp` (new) | D | steps 3-5 content |

Nothing in `nx2/build.py` changes: every file under `gpu/vk/archipelia/` is compiled with ImGui already
(`nx2/build.py:2238-2240`). Non-Windows keeps its stubs: `ws_supported()` is false there (`ap/net/ws_conn.cpp:10`), so
the tab says "not available", and `lobby_discovery.cpp:79` already reports an error.

### 4.5 Coder tasks (parallel; each owns only its files; build and checks after all four land)

All coders: no tests, lint, typecheck, build or app launch; edit, commit, return. Code against 4.2 verbatim. Small
files, one concern each, under 200 lines.

**A. Service and lobby port** (sonnet). Files: `ap_service.h/.cpp`, `ap_settings.h/.cpp`, `ap_core.h/.cpp`,
`ap_core_events.cpp`, `ap_lobby_port.h`, `lobby/lobby_port.cpp` (+ `lobby/lobby_port_report.cpp` if split).
Acceptance:
- `Stage::Browsing` no longer exists; `browse(false)` leaves the stage alone; `browse(true)` changes no stage.
- `leave()` from Joining, Waiting, Ready, Fetching, Connecting, Linking or Playing calls the port's `leave()`, closes
  Archipelago, ends with `stage == Options`, `in_lobby == false`, `error` empty, `join_failed == false`.
- A port report `Failed` gives `stage == Options`, `join_failed == true`, `error` = the error sentence.
- With Lobby on Local + Auto and no settings typed, the port browses `localhost:<local_port>` and starts no scan; LAN +
  Auto starts the beacon scan and browses the compatible servers heard; Manual or Remote browses nothing.
- `scan_error`, `servers`, `check`, `saved_seat` are filled from the discovery, the browser and the seat file; `join_target`
  joins by token (Auto) or code (Manual) with the seat.
- settings.ini round-trips the four new keys; an old file with `lobby_url` loads with that address kept.

**B. Discovery sources and list** (sonnet). Files: `lobby/lobby_sources.h/.cpp`, `lobby/lobby_rows.h/.cpp`,
`tests/archipelia/lobby_test.cpp`, `tests/test_archipelia_lobby.py` (SOURCES list only). Pure code, no sockets.
Acceptance:
- `PlanSources`: the four cases of 4.2 (Remote+Auto behaves as Manual); LAN drops incompatible servers and keeps the order
  heard; `localPort` 0 or out of range falls back to 38290.
- `ManualAddress(Local, "")` = `localhost`, `(Local, ":38291")` = `localhost:38291`, `(Lan, " 10.0.0.5:38290 ")` =
  `10.0.0.5:38290`.
- `MakeList`: an Ok listing gives one row per lobby (non-joinable kept, `joinable` false); Waiting gives a Waiting line;
  Failed a Failed line with the problem; Ok with no lobby an Empty line; the title is the server name, else the address.
- `FollowPick`: same token kept; a rotated token found by name on the same server; gone gives empty.
- Test cases for each line above in `lobby_test.cpp`.

**C. Page frame, steps, Back, non-lobby screens** (sonnet). Files: `ap_steps.h/.cpp`, `ap_stepper_draw.h/.cpp`,
`ap_action.cpp`, `ap_screen_connect.cpp`, `ap_screens.h`, `ap_page.h/.cpp`, `ap_page_draw.cpp`, `ap_row_draw.h/.cpp`,
`ap_screen_options.cpp`, `ap_screen_seed.cpp`, `ap_screen_play.cpp`, `gpu/vk/vk_menu.cpp` (the one line at 10818).
Acceptance:
- `step_of` gives the table of 4.1 for every Stage in both modes.
- Back on step 2 (no session) shows step 1 and the menu stays on the tab; Back while Joining calls `cancel_join()` (no `leave`, the seat stays) and shows
  step 2; Back on step 1 or in a later session step leaves the tab as before; Back while typing drops the text only.
- `Leave lobby` and `Disconnect` land on step 2; the edge into `join_failed` shows step 2 with the error in the action
  line and step 2 red on the stepper.
- Entering step 2 in lobby mode calls `browse(true)`, leaving it `browse(false)`.
- The page draws the connection row on top, the stepper left, the title, the rows, the side pane, and the action line
  with its buttons at the right; mouse clicks hit the stepper (steps 1-2 before a join) and the action buttons.
- The Options screen has no address field; the server fields live on the Connect step.

**D. Lobby screens** (sonnet). Files: `ap_lobby_ids.h`, `ap_join_draft.h/.cpp`, `ap_screen_join.cpp`,
`ap_join_list.cpp`, `ap_join_manual.cpp`, `ap_screen_lobby.cpp`. Uses only `ap_service.h` (4.2) and the declarations
in `ap_screens.h` (4.2); does not edit either.
Acceptance:
- Join lobby rows exactly as 4.3: Lobby on / Detection / Name; Detection is dim and reads Manual on Remote; Left/Right
  change and save them.
- Auto: one row per lobby with server, AP version, seats and admission; picking marks it, sends `target()`, follows a
  rotated token (`FollowPick` through the view's rows by name and server); server lines and the scan error shown; the
  empty hint as written in 4.3; `Refresh` restarts browsing (`browse(false)` then `browse(true)`).
- Manual: Host, Port, Code fields saved to `lobby_url` and `lobby_code`; the target uses `localhost` for an empty Local host.
- The lobby line from `v.check`; Seat shown only with free seats; the saved seat note with `Forget saved seat`.
- `join_ready` false with one sentence: "Pick a lobby from the list, or switch to Manual and type a lobby code.",
  "Enter the server address.", "Enter the lobby code (8 letters and digits, like K7QM-4XT2).", "Enter your player
  name."; `join_go` calls `join_lobby(target)`.
- Steps 3-5 show Server, Lobby, Name, Room, the status lines and the seed sub-stage rows; the lobby token is never drawn.

Merge order: B, A, C, D (A uses B's headers; D and C meet at `ap_screens.h`). Then one checker (sonnet: judgement on a
UI build): the build, `tests/test_archipelia_lobby.py`, `tests/test_archipelia_client.py`. Then a hidden launch to the
tab with the `HOS_OPT_AP_OPEN` hook and a local Archipelia server in network mode `off` (Local) and `lan` (LAN) to see
both lists fill without typing, before the owner's visible test.

## 5. Redesign (owner, 2026-12-02)

The owner's verdict on the first build: "ugly, everything is all over the place". What was wrong, seen on the hidden
screenshots (`X:/triforce-build/runs/i61-tab/`):

- The page drew on the menu's narrow default column: the right box and the action buttons sat on the bare game picture.
- The connection type was a row above everything, changeable from every step.
- The lobby list and its facts were lines of text in the same stack as the settings; the lobby's details had no place.
- Steps 3 to 5 were lines of plain text, some twice ("Joining", "Joining the lobby...").
- An empty list did not say why (the owner's Archipelia had a lobby open but its lobby server was not running).

He asked: the UI fine at every step; the lobby shown in a panel at the right; the connection type is step 1 and is not
changed after.

### 5.1 Steps

| Mode | 1 | 2 | 3 | 4 | 5 | 6 |
|---|---|---|---|---|---|---|
| Lobby | Connection | Options | Join lobby | Host approval | Ready | Playing |
| Server | Connection | Options | Connect | Ready | Playing | |

`Pre` is `Connection`, `Options`, `Join` (`ap_steps.h`). Before a session, Back walks 3 → 2 → 1 and the stepper's lines 1
to 3 are clickable; at step 1 Back leaves the tab. In a session the stepper is not clickable, Back closes the menu (the
session stays), and the connection type cannot change: only Leave lobby / Disconnect end the session and return to step 3.
The step's title over the content: "Connection", "Options", "Join a lobby" / "Connect to a server", "Waiting for the host",
"Getting ready", "Playing".

### 5.2 Layout

One set of bounds for both of our pages, `ap_layout.h` (`ap::page_bounds`, what `rando::bounds` is today, moved and shared;
`rando_layout.*` keeps only what is the Randomizer's). The menu's dark backdrop spans those bounds for the Archipelia page
too (`vk_menu.cpp:7517`, the `kArchipeliaPage` case beside `kRandoPage`). Inside it, left to right:

- the stepper, the Randomizer's sidebar column (20 %);
- the content column: the step's title (gold, as the Randomizer's section header), then the rows in a box;
- the panel at the right (about 40 % of what is left after the stepper), its own box, the full height of the content box;
- the action line under both boxes, inside the backdrop: the status text at the left (only a problem or what the step
  still needs, never the stage's name again), the buttons at the right, all the same plate (`ui::button`), the same
  width, Back always the leftmost of them.

Rows are the Randomizer's size (`lu 112`, its gap). A `Heading` row is a gold caption, not selectable. A `Choice` row is
two rows tall: its label large, its value a line of description in soft ink, a gold mark at its left when `on`. A
`Button` with a value draws the label at the left and the value at the right (6a1983a).

**Title, action line and triggers.** The step's title has room under it before the content box. The action line's status text
starts as far in from the content box's left edge as the buttons end from the panel's right edge. The page's sections are its
steps (I-76, as the Randomizer page's sidebar pages, I-77): the left trigger or PgUp is Back and the right trigger or PgDn is Next
(`Input::sect_prev` / `sect_next`, `section_step`), wherever the step shows that button (Back on steps 2 and 3, Next on 1 and
2, before a session); the prompt bar shows Previous / Next only then. The buttons carry the triggers' icons (ZL / ZR of the
game's icon font, else a ZL / ZR cap; none while the keyboard is the last input used). The menu gives the page the triggers
instead of stepping the tabs with them (the shoulders and Q / E still do). The right stick and the wheel reach the page as
`Input::stick` and `Input::wheel`: the stick scrolls the panel, the wheel what it is over (the panel, the rows' box, the lobby
list). The rows' box scrolled by the wheel leaves the cursor until a key moves it (`State::follow`). Back goes out one level:
the lobby list to the rows, a step to the one before, a join or a connection being made is cancelled; on step 1 or in a
session it closes the menu, as every tab and the Randomizer page's sidebar.

**The Ready step's text** says why the game restarts: the seed is built into a mod and the game loads mods only as it starts.
Restart now saves and closes the game and opens it again; it reconnects to the room by itself and then you play. Until then
the game runs without the seed.

### 5.3 The panel

`State::panel`: a title and `PanelLine`s (`ap_screens.h`). `Heading`: gold caption. `Fact`: label in soft ink at the left,
value at the right (the panel's facts align on one column). `Text`: a wrapped paragraph. `Item`: one entry of a list in a
thin plate, label left, value right, the value coloured by `tone` (Good green, Wait gold, Bad red). `Log`: one console
line, small; with `panel.log` the newest stay in view. The panel never scrolls the content column.

### 5.4 Each step

1. **Connection.** One radio group of `Choice` rows (I-67): "Rejoin the saved seat" (lobby) or "Reconnect to the saved server"
   (shown whenever a saved seat or server exists; the default choice while a seed is on and no room is connected; dim when nothing can be rejoined; the game rejoins by itself at launch when "Auto reconnect" is On, the default, so this is the fallback after a failed rejoin or a lost connection), "Archipelia lobby"
   ("Join a lobby on this computer, your network or the internet. The host builds the seed.") and "Archipelago server"
   ("Connect to a running Archipelago room with a seed you were given."). Choosing a radio only selects it (Confirm or a left
   click); `Next` (button or trigger) acts: rejoin, or go on to Options. The radio mark is centred and padded on all sides with
   the spacing constants. The panel explains the one under the cursor (Rejoin: what it restores, the save file bound to the seed,
   the "Auto reconnect" option, On by default). Action: `Next` (labelled "Rejoin" when Rejoin is chosen).
2. **Options.** Rows: DeathLink, Auto reconnect, a "Randomizer options" button that opens the Randomizer page,
   and a hint at the bottom. The panel of the button lists Preset, Settings string and every option of the Randomizer page with
   its value, grouped by section (`ap_options_lines.cpp` reads them from the Randomizer service's snapshot with the page's own
   `value_text`; no schema is copied), scrolled by whole rows with the right stick and the wheel (`ap_options_draw.cpp`). The
   panel of a switch is its help (see "Option help" below). Names and the panel title are wrapped, never cut with "...".
   Actions: `Back`, `Next`.
3. **Join lobby.** The left column is the "Lobby options" rows (Lobby on, Detection, Name, the Manual Host, Port and Lobby code,
   the Seat row when the lobby has named seats, Forget saved seat). With Auto detection they sit in a box on top (as tall as they
   are, at most 45 of a hundred of the height) and the lobby list is a second box under it (`ap_list_draw.cpp`): the title
   "Lobbies", a small Refresh icon (a circular arrow, no text) at its top right, a plate per lobby (name, "2/4 free"; the picked
   one has a gold dot), scrolling with the wheel. With no lobby the box shows one empty state in its middle (`State::list_empty`,
   `ap_list_empty.cpp`): a gold title ("No lobby found", or "Looking for lobbies..." while a server is asked) and one short
   centred message that says why once (owner, 12-03: never a heading, a source line and a callout repeating each other). Local:
   no lobby open, the server's own failure, or "Archipelia's lobby server is not running on this computer (port N). Start it in
   Archipelia > Servers, then refresh."; LAN: no server heard (with the Windows network sentence), or how many servers were
   heard with no lobby open or not answering; a failed scan in the panel's Bad colour. The panel at the right is the usual one: the help of the option under the
   cursor (Lobby on, Detection, Seat; see "Option help"), else "Lobby details" as `Fact` lines: the lobby picked in the list (Auto)
   or checked (Manual): Lobby, Server, Archipelago, Seats free, Joining, Saved seat, a `Status` while checking or when the check
   failed, "No lobby selected" when none is. Manual has one box of rows and no list; its panel says the lobby is looked up from
   its address and code, then shows the details. Keys: Down from the last row enters the list (Refresh first), Up from Refresh goes
   back to the rows, Up and Down move, Confirm picks the lobby (it is marked, the list stays as it is, only the details change) or
   refreshes, Back goes back, Down past the last lobby reaches the buttons (`ap_list_input.cpp`); on the value rows Confirm and
   Right step the value forward, Left back. The mouse works on the list, the icon and the wheel. Actions: `Back`, `Join lobby`.
4. **Host approval** / 5. **Getting ready** / 6. **Playing** (lobby). Content: the stage as a sentence in large ink
   ("Waiting for the host to approve you", "The host is checking the world", "Ready: the game starts when everyone is",
   "Building the seed", "The seed is built: restart to load it", ...), one short line under it saying what happens next,
   then the stage's buttons (Restart now; Keep the progress / Start fresh; at Playing the checks count, Pause, DeathLink,
   Say, Skip). Panel: title the lobby's name; facts Server, Name, Room (once known); `Heading` "Your worlds" and one
   `Item` per slot of ours (name and game; value its state, toned); "Other players: 2 approved, 1 waiting" when the
   server says it; while building, the build log (`panel.log`); at Playing, the hints and the console (`panel.log`).
   Actions: `Cancel` while joining, else `Leave lobby` (red).
   Server mode 3 **Connect** and 4 **Playing**: the fields in the content; panel: the patch's facts, then the build log;
   at Playing as the lobby's.

`ApView::lobby_room` (`RoomView`) carries our slots, our admission, ready, the lobby's phase and the others' counts from
`lobby.state`.

**Option help (I-65).** The options are not dropdowns, so a value row under the cursor is explained: its description, then
every value with the current one marked (`> `, green) and the mark moving as the value steps; the same look as the Randomizer
page (`rando/rando_help.cpp`, `randomizer-page.md`). `ap_option_help.cpp` holds the words (the tab's own options have no
apworld schema; the Patch row lists the files found), `ap_option_help_out.cpp` lays them out: `help_panel_lines` for the right
panel (Heading, Text, one `Item` per value, tone Good for the current one, a drawn check on it). Where it shows: Options (DeathLink, Auto reconnect) in the right panel, with
the Randomizer's preset and settings string facts kept under a "Randomizer" heading (the cursor never rests on the read-only
list, so replacing them would hide them for good); Join (Lobby on, Detection, Seat) in the right panel too, in place of the
"Lobby details" while the cursor is on such a row (they come back on any other row, and while the cursor is in the lobby list); server Connect
(Patch) in the right panel in place of the server facts. Not covered: Playing's Pause and DeathLink (the panel is the live
hints and console) and the Connection choices (they already explain themselves at the right). Each help ends with the keys:
Confirm, Left or Right on a switch; on Join the same.

### 5.5 Proof before the owner sees it

The launcher takes a hidden screenshot of every step of both modes, in this order, against a local Archipelia server
(lobby with host approval, approved through the admin API, the seed built, the game restarted into Playing): Lobby 1, 2, 3
(empty with no server; listed, Local; listed, LAN), 4 (waiting for approval), 5 (building), 6 (playing); Server 1, 2, 3, 4 (connected, building, restart), 5 (playing).
The lead looks at every picture before the owner gets the build.

### 5.6 Spacing, hover and waiting (I-67)

- **One set of spacing constants**, `ap_layout.h` `namespace space` (layout units; `ui::lu` turns them to pixels): box padding `kBoxSide 50`, `kBoxTop 40`, `kBoxBottom 36`; card padding `kCardSide 40`, `kCardTop 30`, `kCardBottom 30`; title to body `kTitleGap 16`; paragraph gap `kParaGap 22`; card gap `kCardGap 28`; fact gap `kFactGap 12`; heading above/below `kHeadAbove 30`, `kHeadBelow 16`; row padding `kRowPad 50`; radio mark to label `kMarkGap 28`; rim `kRim 28`. Heights are measured with the real wrapped text (`ui::para` with draw off), never guessed; the panel and the Randomizer help share `panel_line_height` so trimming matches drawing. A panel line is drawn whole or not at all.
- **Side menus: hover highlights, a left click selects.** The stepper and the Randomizer sidebar light on hover and only change on a click. Triforce own rows move their focus on hover (hover or press sets `sel`); the content rows here keep that. Keyboard and controller are unchanged.
- **No empty plate.** `panel_draw` returns at once when the title and the lines are both empty (an empty help panel drew a bare brown box on the Randomizer page).
- **Waiting is shown.** `ap_spinner.{h,cpp}` draws a gold spinner from the clock; it is shown on the Join list while scanning, on "Checking the lobby", and on every in-progress sub-step. A wizard step lists its sub-steps (`ap_substeps.cpp`, `Row::Step`): done (check), in progress (spinner), waiting (dim), failed (red with the reason). Host approval: joined, each world checked by the host, the host approves, move on. Ready to Connecting: waiting for the host, patch received, seed built, restart, connected to the room. Server: reaching the server, the room accepts the name. The page redraws every tick once started, so the spinner turns. Not derivable: which of Fetching, Building or Restart failed (the last stage reached is remembered), and the server attempt has no step of its own, so "The room accepts the name" is only a waiting row.

### 5.7 Reading rules for every screen (I-69)

Owner, 2026-12-03: "paragraphs that don't breathe", status needs "a proper component", the radios "in a section with a subtitle", the options panel "full width, ALL the options with a subtitle and a clear definition, a scrollbar". General rules, not one-off patches:

- **Paragraphs breathe.** `kParaGap` is 40 (it was 22: against a 65-unit text line it read as a line break). Consecutive `PanelLine::Text` and `Row::Info` paragraphs are `kParaGap` apart; a `Heading` has `kHeadAbove 64` above it (none when it is the panel's or column's first line) and `kHeadBelow 22` below; a `Section` (smaller) has `kSectionAbove 28` / `kSectionBelow 12`. The Randomizer page's help panel uses the same `panel_draw`, so it follows.
- **Status is a component, not text.** A line that reports a state (not connected, a failed check, a scan error, "played before on this seed", checks done, a refusal) is `Row::Status` in the content column and `PanelLine::Status` in the panel, with a tone (`Say::Info / Good / Warn / Bad`; in the panel `Normal / Good / Wait / Bad`). `ap_status_draw.{h,cpp}` draws it: a darker plate tinted by the tone, rounded corners, a coloured bar at the left edge, a tone icon (i, check, !), the text in bright ink, padded `kCardSide / kCardTop / kCardBottom`. Explanations stay plain `Info` / `Text`. A note of our own (`failed_note`) is a Bad status after the last row, so no row's index moves when it comes and goes. Status rows are not selectable (`row_selectable`).
- **A choice group has a subtitle.** Every group of `Row::Choice` radios is preceded by a `Row::Heading` (Connection: "How to connect"); the other steps' choice-like rows already sit under "Lobby options". Headings are never focusable.
- **The options panel** (Options step, "Randomizer options"): Preset and Settings string first, then per page a Heading, per section a Section, and every non-hidden setting as a `PanelLine::Option` block over the panel's full width: the name at the left in bright ink (wrapping only in the room left of the value), the value at the right edge (a long one wraps in a column of at most half the width; Held ones use the Wait tone), under them the definition (the schema's `tip`, D-26) in soft ink, smaller, across the full width; none when the tip is empty. `kOptionGap` between blocks.
- **Panels scroll smoothly.** `panel_draw` clips to its box (a line may be cut at an edge) and scrolls by layout units (`Panel.scroll`); `ap_scrollbar.{h,cpp}` (shared with the Randomizer page's list) draws the bar in the box's right padding when the lines are taller than the box. Input (`ap_panel_scroll.cpp`, the Randomizer page's help the same in `rando_scroll.cpp`): right stick (`kScrollStick` per tick), mouse wheel over the panel (`kScrollWheel` per notch), Home / End (the ends). PgUp / PgDn are the sections on both pages since I-76. The footer shows "Scroll  R-stick" on a controller or "Scroll  Wheel" on a keyboard only while the panel can scroll. Consoles (`Panel.log`) keep their newest lines instead and have no bar.
