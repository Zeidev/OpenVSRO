# VS2026, console mode, 64-bit servers

What the branch `modernize` adds to the rewrite, how it was checked and what is open.

1. Visual Studio 2026 (MSVC v145) is the default compiler, VC++ 2005 SP1 stays selectable.
2. The servers run with their window or as console programs; `NO_UI=1` leaves the window code out.
3. The servers, the service manager, `GFXFileManager.dll` and the [client](#64-bit-client) also build
   as 64-bit programs. The default is still 32-bit.
4. The code is compiled as C++20, with precompiled headers and in parallel.

One source tree serves all of it. The bytes of the packets, to the client and between the servers,
are the same in every build, so servers of different builds work in one farm.

## Options

```bat
build.cmd servers gameserver gfxfilemanager client launcher
build.cmd TOOLSET=vc80 servers gameserver gfxfilemanager client launcher
build.cmd ARCH=x64 servers gameserver gfxfilemanager smc_all client
build.cmd NO_UI=1 servers gameserver gfxfilemanager
```

| Option | Values | Output |
|---|---|---|
| `TOOLSET` | `v145` (default), `vc80` | `build`, `build\vc80` |
| `ARCH` | `x86` (default), `x64` (v145 only) | `build\x64` |
| `NO_UI=1` | servers and `GFXFileManager.dll` without window code | `build\noui`, `build\x64\noui` |
| `PCH=0` | without the precompiled headers, shows a missing `#include` | |
| `FAST=1` | no link time code generation, for development | `...\fast` |
| `WIRE_CHECK=1` | writes the packet types into the objects, see [Packets](#packets) | `...\wire` |

At run time:

| Setting | Meaning |
|---|---|
| `Server.cfg`: `ServerUI "window"` or `"console"` | how the servers run; `window` when it is missing |
| `-window`, `-console` | the same on the command line, it wins over `Server.cfg` |
| `Server.cfg`, `GatewayServer`: `IBUVEnabled "0"` | login without the image code and without `ImageTrans.dll` |

A console server writes its log to standard output and takes the commands `help`, `status`,
`servers`, `dump`, `log`, `suspected`, `reload` and `quit`. It needs no `ServerFrameworkRes.dll`.
Ctrl+C, `quit`, the stop event of MachineManager and a closed console window all end it the way
the window does. No message box and no assertion dialog waits there, they go to the log.

## C++20 and precompiled headers

The Visual Studio 2026 builds use `/std:c++20`, which includes `/permissive-`. Under these rules a
string literal does not convert to `char*`, a name of a dependent base class needs `this->` or a
qualifier, and an array passed to an overloaded template may pick another overload. The last one
changes data without a warning: a `char[N]` went out raw instead of as a string. The
[packet check](#packets) between vc80 and v145 finds that.

`JMX_Library\BSLib\Pch.h` holds the Windows and C++ library headers, `SR_GameServer\Pch.h` also the
headers of the game server. The VC++ 2005 build has no precompiled header, so it needs every
`#include` in its place.

## Visual Studio 2026 instead of VC++ 2005

The base is Wegs96's pull request 22. What differs between the two compilers and what was done:

| Subject | VC++ 2005 | Now, both compilers |
|---|---|---|
| A failed check of a container (`vector[]`, `end()` of a map or list) | throws `std::out_of_range`, which the packet handlers catch | the same. The current library would end the process. `tools\gen_stl.py` makes checked copies of its headers, `JMX_Library\BSLib\Toolset.h` turns the failure into the exception |
| Container sizes | checked iterators | `_ITERATOR_DEBUG_LEVEL=1` gives the same sizes. Iterators have 12 instead of 8 bytes; a layout that holds one names both values, `BS_LAYOUT(<VC++ 2005>, <v145>)` |
| Floating point | x87 | `/arch:IA32`. With SSE2 3,588 of 1,000,000 results of a float to integer test were 1 off, with x87 none |
| Layout asserts | | the 200 that did not compile any more are back, with a value for each compiler |
| `printf` of a float | rounds half away from zero | the same, through `legacy_stdio_float_rounding.obj` |
| DEP | off | on (`/NXCOMPAT`). The thread thunk is gone since 9662e4d7 |
| Address layout | fixed | fixed (`/DYNAMICBASE:NO`) |
| Heap | a damaged block is often survived | the same on x86, because the exes say subsystem 5.01. A 64-bit process always ends |
| An exception out of a destructor | allowed | the same, `/Zc:implicitNoexcept-` |
| `<hash_map>` | `stdext::hash_map` | `JMX_Library\BSLib\StdextHash.h`, see below |

Checked without finding a difference: invalid parameters of the C library, `scanf`, the order of
static initialisers, every comparator given to `sort` (all are strict weak orderings, equal
elements keep the same order in both), and the places where the order of evaluation of arguments
could matter.

### Hash containers

The current library has no `stdext::hash_map`. `StdextHash.h` provides the same interface over
`std::unordered_map`; only its VC++ 2005 branch still includes `<hash_map>` and `<hash_set>`.
Servers, client and service manager all use this header.

A loop over such a container visits the elements in another order than before. The compiler marked
82 places, all were read one by one.

- **Servers, libraries, service manager (43):** they clean up, send the same message to everybody,
  pick at random or take any of equal elements. None depends on the order.
- **Client (39):**
  - Cleanup, counting, searching for one unique value, recolouring every guild name, or filling a
    sorted map whose keys are unique code names: the order has no effect.
  - The guide of the world map (`CNIFWorldMapGuide::BuildGuideIndexes`) keeps the first entry of
    equal keys, and `FindMapIdByGuideName` returns the first area with a name. The order would
    count if `worldmapguidedata.txt` had such duplicates with different values. The file of the
    1.188 client has none (45 areas, 365 monsters).
  - The large map objects of a region are queued for drawing in hash order
    (`SWorld::RenderVisibleObjects`). The depth buffer decides what is in front. The fog models,
    which do change the models after them, are queued by name and never come from this container.
    Where two transparent large objects of one region overlap, the blending order can differ from
    the original's, which was arbitrary too.
  - Only lists for the eye change their order: the command and waypoint completion of the GM
    console (F1, waypoints), its waypoint list and file, and the window statistics in the debug
    output.

## 64-bit servers

- A network, file or database structure keeps its size (`BS_WIRE_ASSERT`). The layout asserts of
  the originals count in x86 builds only.
- `SERVER_BODY`, `CERT_SHARD` and `CERT_FARM_CONTENT` hold pointers that the originals send along.
  They keep 4 bytes there (`JMX_Library\BSLib\WirePtr.h`). The same goes for the job pointers that
  travel to another server and back.
- Parameters that carry a pointer are `DWORD_PTR`, which is `DWORD` on x86. Offsets in the game
  server became named members. Some were wrong on x86 as well: the code names of triggered actors,
  temple gates and fortress logs were read 4 bytes too far.
- ODBC lengths are `SQLLEN`. Values bound by the column type keep the size of that type.
- The compiled event scripts come from a 32-bit `luac`; Lua reads them in a 64-bit server too.
- Floating point is SSE2, x64 has no other. Compared with x86, about 360 of 1.8 million integer
  results of the game math are 1 off, none more.
- `ServerFrameworkRes.dll` is opened for its resources only, so the 32-bit one works.
- A 32-bit DLL in a 64-bit server is refused with a line in the log. AgentServer then runs without
  XTrap and GlobalManager without billing. GatewayServer does not start without `ImageTrans.dll`
  unless `IBUVEnabled` is `"0"`.

### Packets

```bat
build.cmd WIRE_CHECK=1 servers gameserver
build.cmd WIRE_CHECK=1 ARCH=x64 servers gameserver
python tools\check_packets.py
python tools\check_layouts.py
```

`check_packets.py` lists every type that goes into or comes out of a message, a byte stream, a
reference data row or a game file, with its size, for both builds. It fails when one differs or
when it is a pointer. `check_layouts.py` reads the PDB files and compares every field of these
structures: offset, size and kind. That finds a member that moved while the size stayed the same.
With the targets `smc_all client_lib` added to both builds they cover the service manager and the
client too. They cannot see a wrong length in a raw `WriteBytes`; the farm tests cover that.

### 64-bit client

```bat
python -I toolchain\fetch_d3dx.py
build.cmd ARCH=x64 client gfxfilemanager
```

- The script downloads the last D3DX 9 (`toolchain\d3dx`). `D3DX9_43.dll` from its `bin\x64` folder
  and the 64-bit `GFXFileManager.dll` go next to the client. The other DirectX parts are in the
  Windows SDK, `DXSDK_LIB` is not used. The pk2 files are the same.
- The original keeps pointers in 32-bit members in about 900 source lines: list box data, window
  parameters, animation events, the keys of the texture and geometry maps. They are
  `DWORD_PTR`/`INT_PTR` now, which is the old type on x86. The exe may use addresses above 2 GB.
- Members that are read from a file keep 4 bytes, for example the element indices of a mesh.
- Code that read another class through fixed x86 offsets now uses that class's members, in the
  32-bit client too.
- With `set CL=/w34263 /w34264` before the build the compiler names a virtual function that no
  longer overrides its base because only one of the two was widened.

## Tests

Without a database (`build.cmd tests gamemath`, also in CI):

| Test | What it shows |
|---|---|
| `tests\StlChecks.cpp` | every failed container check is an exception that can be caught |
| `tests\ThreadDep.cpp` | threads of all kinds start with DEP on |
| `tests\CrtRuntime.cpp` | `printf`, `scanf`, sorting and the C library behave as recorded from VC++ 2005 |
| `tests\GameMath.cpp` | prints parameters, damage and positions (with map data also cells, moves and sight); `tools\compare_math.py` compares two builds |
| `tools\check_packets.py` | packet and file types of x86 and x64, or of the two compilers |
| `tools\check_layouts.py` | the fields of these structures |
| `tools\check_imports.py <folder>` | a NO_UI build imports no window DLL |

With a farm ([INSTALL.md](INSTALL.md) describes the setup):

```bat
python tests\run_servers.py --bin build\x64\bin --run <server folder> --gateway <ip>:15779 --manager <ip>:15880
```

It starts the certification server and the eight servers, puts the farm into service, plays with a
scripted client and stops everything again. `--ui`, `--stop`, `--restart` and `--replace
NAME=<folder>` select window or console mode, the way of stopping, a restart through
MachineManager, and servers from another build. `--play <account>` adds `world_play.py`: items,
monsters, shops, skills and a party. `world_survey.py` tries every item, monster, skill and NPC of
the database.

Use a database of your own for this. The clients need the account `test` and the service manager
account `smc`. The account for `world_play.py` and `world_survey.py` needs `sec_content` 1, the
rights 1 and 28 to 32 of group 1 in `_SecurityDescriptionGroupAssign`, and its address in
`_PrivilegedIP`.

## Results

State of 12 December 2026, Windows 11, Visual Studio 2026 (14.51).

### Builds

All end with 0 errors.

| Configuration | Targets | Where |
|---|---|---|
| vc80 x86 | 8 servers, `GFXFileManager.dll`, client, launcher | here and in CI |
| v145 x86 | the same | here and in CI |
| v145 x64 | 8 servers, `GFXFileManager.dll`; no C4302, C4311 or C4312 | here and in CI |
| v145 x86 and x64, `NO_UI=1` | 8 servers, `GFXFileManager.dll`; no window DLL imported | here and in CI |
| v145 x86 and vc80 | service manager and its plugins (`smc_all`) | here |
| v145 x64 | client, service manager and its plugins; no C4302, C4311 or C4312 | here |

CI is `.github\workflows\modernize.yml`. It also runs the tests, compares the game math of the
three compilers and checks the packet types.

### Tests without a farm

| Test | Result |
|---|---|
| `StlChecks`, `ThreadDep`, `CrtRuntime` | pass on vc80 x86, v145 x86 and v145 x64 |
| `GameMath`, 1,819,834 lines | vc80 and v145 x86 are identical byte for byte. x64: 361 integers 1 off, none more; sight and navigation identical |
| Packet and file types, servers, service manager and client | 159 types in 2,549 objects, no difference between x86 and x64 |
| Fields of these structures | 92 structures, no difference between x86 and x64 |

### Farm

A real start each time: certification server, eight servers, farm into service, login of a scripted
client, enter the world, walk, chat, logout, clean stop with exit code 0. "Play" is
`world_play.py` and five clients at once.

| Servers | Mode | Stop | Result |
|---|---|---|---|
| vc80 x86 | console | `quit` | pass, play |
| vc80 x86 | window | close | pass |
| v145 x86 | console | `quit` | pass, play |
| v145 x86 | window | close | pass |
| v145 x86, `NO_UI` | console | stop event | pass |
| v145 x64 | console | `quit` | pass, play |
| v145 x64 | window | close | pass |
| v145 x64 | console | Ctrl+C | pass |
| v145 x64 | console | MachineManager stops and starts SR_GameServer and AgentServer | pass |
| v145 x64, `NO_UI` | console | stop event | pass |
| v145 x86 with the game server, gateway, farm manager and machine manager of x64 | console | `quit` | pass, play |
| v145 x64 with the same four of x86 | console | `quit` | pass, play |
| v145 x64 with GlobalManager and SR_ShardManager of vc80, AgentServer of x86 `NO_UI` | console | `quit` | pass |
| v145 x86 with game server and gateway of x64, AgentServer of x64 `NO_UI`, GlobalManager of vc80 | console | `quit` | pass, play |

The certification server in these runs is an existing build of `Replace.Certification` with the
databases in SQL Server LocalDB.

GlobalManager writes one dump file in each run, for an assertion about the certification data that
the VC++ 2005 build reports as well. The servers run on.

One more run of the vc80 farm failed while two full builds were running on the same machine: the
database did not answer a skill request in time. The repetition without other load passed.

### Packets to the client

`tests\compare_packets.py` compares what the farms sent to the same client during "play", with the
vc80 farm as the reference: v145 x86, v145 x64 and the mixed farms. 96 opcodes are in all
logs. None has another size, more than 50 are equal byte for byte. The rest differs in object IDs,
session keys, random numbers and positions, as between two runs of one build.

### Game client

| Client | Farm | Seen |
|---|---|---|
| v145 x86 | x64 | login, character selection, world, walking, inventory, exit through the menu; position and logout time were stored |
| vc80 x86 | x64 | the same |
| v145 x64 | x64 | the same, also the windows for character, skills, community, alchemy and quests |
| v145 x64 | x86 and x64, C++20 | login, character selection, a dungeon with monsters, exit through the menu code |

A character that was given skills without skill point costs (38 of the 247 that `world_survey.py`
learns) ends every client when it enters the world: the skill window of the original checks
`pSkill->pSkillData->GetData()->m_nReq_Sp`. The vc80 client stops at the same line.

### Other comparisons

`world_play.py` gives the same 127 results on x86 and x64 servers, `world_survey.py` the same
answers for all items and monsters.

## Open

- **Packets between the servers** were not recorded. Their types have the same sizes
  (`check_packets.py`) and servers of different builds work together.
- **Image code, XTrap and billing on x64.** There is no 64-bit `XTrap4Server.dll` or billing
  DLL. `ImageTrans.dll` builds for x64 from the source here, its images were not looked at there. Refusing the 32-bit ones was tested, working ones could not be.
- **Certification server.** The Rust server in this repository was not built here (no Rust
  toolchain on the machine).
- **Linux.** Nothing was compiled or run there. [LINUX.md](LINUX.md) lists what is missing.
- **Launcher.** It builds here with the MFC of toolset 14.44, because the MFC component of 14.51 is
  not installed; CI uses the runner's. It was not started against a patch server.
- **Service manager.** It builds. `tests\service_manager.py` talks to the servers in its place; the
  program itself was not clicked through.
- **Load and time.** The longest run was some hours with a handful of clients. Nothing was tested
  with many players or over days.
- **Fortress war, job caravans, guild functions and quests** have no scripted test. Their code was
  compiled and read, not played.
- **64-bit client.** Chat by keyboard, NPCs, fights, skills, teleporting, sound and long sessions
  were not tested.
- **Dungeon paths of monsters.** In the Tomb of Qin-Shi the servers assert in
  `CRefBlock::GetPortalPoints`: the cell of a monster that walks home is not in the table of its
  block (cell 541 of 485). x86 and x64 do the same. It was not compared with the original yet.

## Bugs fixed on the way

Not caused by a compiler, found by these tests:

| ID | Bug |
|---|---|
| NET-012 | keep-alive connects could lock up the network engine for good |
| MM-003 | MachineManager ended a server without giving it the chance to stop |
| GS-1331 | the party of an object that is no player was read |
| GS-3312 | the same for the party of a skill parasite |
| GS-694 | the package item job used the update of another job |
| | the Lua state of the event scripts was closed once per event at the exit |
| | a server that ended before its start was complete crashed |
| | the XTrap functions were called when the DLL was missing |
| | a bound database fetch reserved 4 bytes for each column's indicator, but the row layout spaces them by a `SQLLEN`; on x64 (8-byte `SQLLEN`) loading the reference tables overran the fetch buffer |

## Merging upstream

```bat
git fetch origin
git switch modernize
git merge origin/master
```

Upstream code is x86 code. After a merge:

1. `build.cmd FAST=1 ...`, `build.cmd TOOLSET=vc80 FAST=1 ...` and `build.cmd ARCH=x64 FAST=1 ...`.
   New code has to compile with both compilers. In the x64 build warnings C4302, C4311 and C4312 (a
   pointer cut to 32 bits) have to stay at zero in the servers.
2. New code that includes `<hash_map>` or `<hash_set>` takes `BSLib/StdextHash.h` instead, the
   current library has neither. Read every new loop over such a container: its order differs between
   the compilers, see [Hash containers](#hash-containers).
3. A new `C_ASSERT` with an iterator in the structure needs `BS_LAYOUT`. A structure that goes into
   a message, a file or a database row takes `BS_WIRE_ASSERT`.
4. The x64 build does not notice new code that uses a fixed offset, `*(DWORD*)((BYTE*)p + 0x1C)`.
   Search the merge for it and use the member.
5. `build.cmd NO_UI=1 servers gameserver gfxfilemanager`, then
   `python -I tools\check_imports.py build\noui\bin`. New window code in a server shows up here.
6. `check_packets.py`, then the farm tests.
7. Files that were added or removed: `python tools\gen_ide_projects.py`.

A push to `modernize` runs the builds, `check_imports.py` and `check_packets.py` in CI. It does not
fail on the warnings of step 1; look for them in the log of the x64 build.

Conflicts are likely in `targets.py`, `ServerApp.cpp`, `MachineManagerMainProcess.cpp` and in
message handlers, whose context parameter is now `DWORD_PTR`. For a handler take upstream's body
and keep the type.

### When upstream takes pull request 22

This branch contains Wegs96's pull request 22 (`ba77caef`), merged in `a795989e`. On 12 December
2026 it was still open upstream. What a later merge does depends on how upstream takes it. Both
cases were simulated with `git merge-tree`, with the conflicts of the pull request solved as in
`a795989e`:

| Upstream takes it as | Conflicts here |
|---|---|
| a merge commit | 1, `QuestGameServer.cpp` |
| a squash or rebase | 56 for the squash: git does not see that the changes are already here |

For a squash, `<squash>` being its commit on `origin/master`:

```bat
git merge <squash>~1
git diff a795989e <squash>
git merge -s ours <squash>
git merge origin/master
```

The first line brings everything before the squash. `-s ours` records the squash as merged and
changes no file, so anything in it that this branch does not have is lost. The `git diff` shows that
part, next to what the first line has merged already; carry it over by hand. The last line merges the
rest as usual. After a rebase do the same with the first and last commit of the pull request:
`<first>~1` in the first line, `<last>` in the other two.

Do not merge a squash the plain way. Apart from the conflicts, git then deletes three files without
asking: the pull request drops VC++ 2005, this branch brought them back. They are
`toolchain\fetch_msvc8.ps1`, `JMX_Library\BSLib\allocator.h` and
`JMX_Library\BSLib\ClientStl\xmemory`. The steps above and a merge commit keep them.
