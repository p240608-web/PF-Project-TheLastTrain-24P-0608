# THE LAST TRAIN

**CS-1002 Programming Fundamentals (AI & DS) - Semester Project**
**Student:** Abu Waqas  |  **Roll No:** 24P-0608  |  **Language:** C++17 (no classes)
**Repository name:** `PF-Project-TheLastTrain-24P-0608`  |  **Release tag:** `v1.0.0608`

THE LAST TRAIN is a deterministic, text-based rescue game. You explore a 5-floor building with 20 rooms,
rescue an injured passenger and a stranded cat, find three clue digits, open the Security Cabinet to get the
Train Key, and board the train at the Train Boarding Platform before **Energy** or **Time** reaches zero.

There is no randomness. The same commands always give exactly the same result.

---

## 1. Folder structure

```
PF-Project-TheLastTrain-24P-0608/
├── README.md                      this file
├── TheLastTrain-24P-0608.pptx     presentation
├── CMakeLists.txt                 (from the starter code, optional)
├── include/                       config.h state.h level.h simulator.h physics.h
│                                  switches.h logger.h util.h viewer_iface.h
├── src/core/                      main_core.cpp level.cpp simulator.cpp physics.cpp
│                                  switches.cpp logger.cpp util.cpp viewer_iface_core.cpp
├── data/                          building.txt, initial-state.txt, input_*.txt (test inputs)
├── out/                           savegame.txt, game_summary.txt (sample completed run)
└── docs/                          Project_Diagram.jpg, Flowchart.png, ConsoleUI.png,
                                   run_tests.sh, Test_Results.txt
```

## 2. Build and run

Use g++ with C++17. Run everything **from the project root folder** (the one that contains `data/` and `out/`),
because the game uses relative paths such as `./data/building.txt`.

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train            # Windows: last_train.exe
```

The build gives **0 errors and 0 warnings**. (CMake also works: `cmake -S . -B build && cmake --build build`.)

You can also play from a file of commands: `./last_train < data/input_win_full.txt`

## 3. How to play

At the start choose `1` New game, `2` Load saved game, or `3` Quit. For a new game you **choose your start room**
(`START_ROOM: PLAYER_SELECTS` in `initial-state.txt`). Type floor and room, for example `4 2` or `F4-R2`.

| Command | What it does | Cost |
|---|---|---|
| `move <floor> <room>` or `move F4-R1` | Go to a connected room | door/stairs -2E -1T, window -3E -2T, lift -4E -3T |
| `inspect` | Search the room (this is how clue digits are found) | -1E -1T |
| `collect <item>` | Pick up an item (`key`, `pack`, `toolkit`, `fuse`, `pass`, `medkit`, `card`, `carrier`, `token`) | -1E -1T |
| `use <item>` | Use a carried item (`fuse`, `medkit`, `carrier`, `trainkey`) | -1E -1T |
| `unlock <code>` | Enter the 3-digit code at the Security Cabinet (F5-R1) | -1E -1T when correct |
| `board` | Same as `use trainkey` at F5-R2 | -1E -1T |
| `save` / `load` | Save or load `./out/savegame.txt` | free |
| `map`, `help`, `quit` | Refresh the screen, show help, end the session | free |

**Invalid or rejected commands never cost Energy or Time** (wrong room number, wall, locked door, missing item,
wrong code, unknown word, ...). They are shown in red-style `[!]` messages and counted as "REJECTED" in the audit.

The screen shows: building map (your room in `<...>`), current room and floor, Energy and Time bars, Score,
Inventory, Lift status, items in the room, clue notebook, objective checklist and the command list.

### Which start rooms can be won?
Time is very short (50). I checked every start room with a search program and then confirmed with the real game:

| Start room | Result (checked in the game) | Input file |
|---|---|---|
| **F4-R2** Medical Room | Full 520 points, Energy 69, Time 1 | `data/input_win_full.txt` |
| **F4-R1** First Aid Station | Full 520 points, Energy 21, Time 2 | `data/input_win_full_from_F4R1.txt` |
| **F5-R1** Security Room | Full 520 points, Energy 19, Time 1 | `data/input_win_full_from_F5R1.txt` |
| F5-R2 / F5-R3 / F5-R4 | Victory, 480 points (without Fuse and Lift Pass) | `data/input_win_min_from_F5R2.txt` ... |
| Any room on Floors 1-3, F4-R3, F4-R4 | Cannot be won in time (see `data/input_defeat.txt`) | |

## 4. Rules used (from the requirements PDF)

* Start: Energy 100, Time 50, Score 0, empty inventory. Energy and Time stay between 0 and 100.
  If either reaches 0 before the mission is finished, the mission fails.
* Score (max 520): Master Key 10, each clue digit 10, cabinet unlocked 30, Train Key 10, passenger 100, cat 100,
  Fuse installed 20, Lift Pass 20, train prepared and boarded 100, mission victory bonus 100.
* Energy Pack +25 Energy (two packs in F1-R4), Emergency Toolkit +15 Energy, Observation Token +15 Time (single use).
* Cabinet code is **427**. Clue digits: **4** at F3-R2, **2** at F4-R3, **7** at F5-R1 (found with `inspect`).
* Locked door F3-R1 <-> F3-R2 needs the Master Key. Lift 2 (F2-R4, F4-R4, F5-R4) works after the Fuse is installed
  at F3-R4 **and** the Lift Pass is collected; before that the Emergency Access Card gives 3 emergency trips.

### Decisions I made where the PDF was not exact (please check with your teacher's handout)
1. **MAX_TIME = 100.** The PDF says Energy and Time are limited to 0-100, but the starter `config.h` had `MAX_TIME = 50`.
   I followed the PDF. To change it, edit one line in `include/config.h`.
2. **Energy Pack / Toolkit / Token** use the table rows exactly: +25 Energy, +15 Energy, +15 Time. They do **not**
   also pay the normal -1/-1 pickup cost. (With this reading the full 520-point run is possible; with the extra cost it is not.)
3. **Lift 1** connects the rooms R2 and R3 of Floor 1 with R2 and R3 of Floor 2 (any of the four to any on the other floor).
   The `L1` mark on the map between R2 and R3 is the lift shaft, not a walkable door.
4. **Cabinet:** the right code gives +30 (cabinet) and +10 (Train Key) together, and the Train Key goes into the inventory.
5. **Victory:** use the Train Key at F5-R2 after the passenger is rescued and the cat is secured. This gives +100 (train
   prepared and boarded) and +100 (victory). Fuse and Lift Pass are optional extra points.
6. The passenger is rescued with the Medical Kit **in F4-R1**; the cat is secured with the Cat Carrier **in F3-R3**.
7. If an action takes Energy or Time to 0 and it is not the winning action, the mission fails. Victory is checked first.

## 5. C++ concepts used (and where)

| Concept | Where |
|---|---|
| Functions (modular) | every `.cpp`; the 9 required functions are `loadBuildingMap`, `validateStartingRoom`, `handleMoveCommand`, `handleInspectCommand`, `handleCollectCommand`, `handleUseCommand`, `saveGameStateToFile`, `loadGameStateFromFile`, `writeGameSummaryReport` |
| 1D arrays | `inventory[10]`, `objectives[16]`, item and objective tables |
| 2D arrays | `horizontalConn[5][3]`, `entityCounts[5][4]`, `ROOM_NAMES[5][4]`, BFS `visited[5][4]` |
| 3D array | `roomEntities[5][4][5]` (items in every room) |
| Character arrays | command words, file lines, names, item symbols |
| Structs (no classes) | `Command`, `AuditEntry`, `RoomPos`, `EntityInfo` |
| Pointers | `char* list = roomEntities[f][r]` (one room's items), `const EntityInfo*` table lookup, `AuditEntry* entry` |
| Dynamic memory | line buffers (`new char[]`), symbol counter (`new int[256]`), the audit log (array that doubles with `new[]` / `delete[]`, `new (std::nothrow)` checked) |
| File handling | read `building.txt`, `initial-state.txt`; write `savegame.txt`, `game_summary.txt` |
| Input validation | `parseIntStrict`, room range checks, item checks, the whole save file is checked before it replaces the game state |

### Map parsing (level.cpp)
Each floor in `building.txt` is two lines: a label line (`F5-R1 D F5-R2 ...`) and an object line (`7 ^ | | @ | &`).
The program finds the four `F#-R#` labels, reads the symbol between two labels (`D`, `W`, `L`, `#`, `L1`), and then reads
the object line column by column: the columns of room *k* run from its label to the next label. The legend and the
lift column on the right are never read. `)` stands for the two Energy Packs. After parsing, the program checks that all
16 required symbols exist.

### Reachability (BFS)
`countReachableRooms()` starts at the chosen room and visits neighbours with a queue (an array of `RoomPos`).
A start room is valid when all 20 rooms can be reached (locked door and lifts count because their keys exist).

### Memory safety
Every `new` has a matching `delete[]`, allocation uses `nothrow` and is checked, arrays are range-checked before use,
and the program was also run with AddressSanitizer + UBSan (no errors).

## 6. File formats

* `data/building.txt` - ASCII map (read only, never overwritten).
* `data/initial-state.txt` - `KEY: VALUE` lines (Energy 100, Time 50, Score 0, empty inventory, all flags NO).
* `out/savegame.txt` - player room, Energy, Time, Score, emergency trips left, inventory, 16 objective flags and
  the items still in each of the 20 rooms (so collected items stay collected after loading).
* `out/game_summary.txt` - result, final score, remaining resources, checklist and a **session audit** (every command,
  accepted or rejected, with Energy/Time/Score after it). It has no date or clock, so identical runs give identical files.

## 7. Testing and determinism

```bash
bash docs/run_tests.sh        # builds, runs all scenarios, prints PASS / FAIL  (result: 44 passed, 0 failed)
```
Tested: normal and invalid movement, locked door, windows/stairs/lifts, Lift 2 before repair (3 emergency trips, 4th rejected)
and after repair, item collection and use, clue digits, wrong and right cabinet code, Energy and Time limits (never above 100),
save, load, resume in a new program run, damaged save file refused, victory (6 start rooms), defeat by Time, defeat by Energy.
Full output is in `docs/Test_Results.txt`.

**How to verify deterministic output yourself** (same input three times -> identical files):
```bash
for i in 1 2 3; do ./last_train < data/input_win_full.txt > run$i.txt; cp out/game_summary.txt summary$i.txt; done
md5sum run1.txt run2.txt run3.txt summary1.txt summary2.txt summary3.txt     # Mac: md5 -r ...   Windows: certutil -hashfile
cmp summary1.txt summary2.txt && cmp summary2.txt summary3.txt && echo "IDENTICAL"
```

## 8. Not implemented / limits (honest list)

* Tested on Linux with g++ 13.3 only. I did not run it on Windows or macOS (the code has `_WIN32` guards for the terminal check).
* The 8-page original handout was not available to me, only the 5-page working copy, so the decisions in section 4 should be checked against it.
* `.pptx` was built from code and checked by converting to images; open it once in PowerPoint to be sure fonts look right.

## 9. Upload to GitHub and create the release

1. On GitHub open `github.com/AdilMajeed/The_Last_Train` and click **Fork** (your account).
2. In your fork: **Settings -> General -> Repository name** -> `PF-Project-TheLastTrain-24P-0608` -> **Rename**. Make sure it is **Public**.
3. Clone it and copy this project over the starter files (keep the folders `include/ src/core/ data/ out/ docs/`):
   ```bash
   git clone https://github.com/<your-username>/PF-Project-TheLastTrain-24P-0608.git
   cd PF-Project-TheLastTrain-24P-0608
   # copy everything from the unzipped TheLastTrain-24P-0608.zip into this folder (overwrite files), then:
   g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train      # quick check
   git add .
   git commit -m "Complete The Last Train project (24P-0608)"
   git push origin main        # use "master" if your default branch has that name
   ```
4. Create the tag on the commit you will demonstrate, and push it:
   ```bash
   git tag -a v1.0.0608 -m "The Last Train - final submission 24P-0608"
   git push origin v1.0.0608
   ```
5. On GitHub: **Releases -> Draft a new release** -> choose tag `v1.0.0608` -> title `v1.0.0608` -> attach
   `TheLastTrain-24P-0608.zip` -> **Publish release**.
   (Or with GitHub CLI: `gh release create v1.0.0608 TheLastTrain-24P-0608.zip --title "v1.0.0608" --notes "Final submission"`)
6. Copy the repository link and submit it on Google Classroom **before 29 November 2026, 11:59 PM**.
7. Demo tip: `git checkout v1.0.0608`, build, and run `./last_train < data/input_win_full.txt`.
