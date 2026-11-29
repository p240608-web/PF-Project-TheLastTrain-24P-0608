#include "simulator.h"
#include "level.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include <cctype>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <new>

// Game ko run karne aur player ki actions handle karne ka code

// ===========================================================================
// Choti choti output functions
// ===========================================================================

// Jab koi command sahi na ho to ye message show hoga.
// Is case mein energy aur time waste nahi honge.
static void printRejected(const char* message) {
    std::cout << "\n  [!] " << message << "\n      (rejected - no Energy or Time used)\n";
}

// Move ya action karne ke baad kitni energy aur time use hua wo show karna
static void printCost(int deltaEnergy, int deltaTime) {
    std::printf("      Cost: %+d Energy, %+d Time\n", deltaEnergy, deltaTime);
}

// Player ne ab tak kaun se clues find kiye hain wo show karna
static void printClueNotebook(const bool objectives[NUM_OBJECTIVES]) {
    std::printf("\n  Clue notebook (cabinet code):  [%c] [%c] [%c]\n",
                objectives[OBJ_CLUE_4] ? '4' : '_',
                objectives[OBJ_CLUE_2] ? '2' : '_',
                objectives[OBJ_CLUE_7] ? '7' : '_');
}

// ===========================================================================
// Commands handle karne wale functions
// ===========================================================================

// Player ko ek room se doosre room mein move karna
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational) {
    // Pehle check karna ke floor aur room sahi hain
    if (!isValidRoom(targetFloor, targetRoom)) {
        printRejected("That room does not exist. Floors are 1-5 and rooms are 1-4.");
        return false;
    }

    // Agar player pehle se isi room mein hai
    if (targetFloor == currentFloor && targetRoom == currentRoom) {
        printRejected("You are already in that room.");
        return false;
    }

    // Check karna ke dono rooms ke beech direct rasta hai ya nahi
    char link = CONN_NONE;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, link)) {
        if (link == CONN_SOLID_WALL) printRejected("A solid wall blocks the way. There is no passage there.");
        else if (link == CONN_LIFT1) printRejected("There is no door between R2 and R3 on this floor. Use Lift 1 (F1 <-> F2, rooms R2/R3).");
        else printRejected("There is no direct way from here to that room. Check the map for doors, windows, stairs and lifts.");
        return false;
    }

    // Lift use karne se pehle uska floor aur status check karna
    if (link == CONN_LIFT1 && !canUseLift1(currentFloor, targetFloor)) {
        printRejected("Lift 1 only travels between Floor 1 and Floor 2.");
        return false;
    }
    if (link == CONN_LIFT2 && !canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)) {
        printRejected("Lift 2 is out of order. Install the Fuse at F3-R4 and collect the Lift Pass,\n"
                      "      or use the Emergency Access Card (you have no emergency trips left).");
        return false;
    }

    // Locked door ya emergency card ka check karna
    if (!canTraverse(targetFloor, targetRoom, link, inventory, inventoryCount, emergencyTripsLeft, lift2Operational)) {
        if (link == CONN_LOCKED_DOOR) printRejected("The door is locked. You need the Master Key.");
        else if (link == CONN_LIFT2) printRejected("Lift 2 is out of order. You need the Emergency Access Card, or repair the lift.");
        else printRejected("You cannot go that way.");
        return false;
    }

    // Agar sab checks pass ho gaye to player move kar sakta hai
    int deltaEnergy = 0;
    int deltaTime = 0;
    if (!getMoveCost(link, deltaEnergy, deltaTime)) {
        printRejected("Unknown kind of passage.");
        return false;
    }

    // Agar Lift 2 emergency mein use ho rahi hai to ek trip kam kar do
    bool emergencyTrip = (link == CONN_LIFT2 && !lift2Operational);
    if (emergencyTrip) emergencyTripsLeft--;

    // Energy aur time update karna aur player ki new position set karna
    applyResourceDelta(energy, time, deltaEnergy, deltaTime);
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    const char* how = "through the door";
    if (link == CONN_WINDOW) how = "through the window";
    else if (link == CONN_STAIRS) how = "up/down the stairs";
    else if (link == CONN_LIFT1) how = "in Lift 1";
    else if (link == CONN_LIFT2) how = lift2Operational ? "in Lift 2" : "in Lift 2 (EMERGENCY trip)";

    std::printf("\n  You go %s to F%d-R%d %s.\n", how, targetFloor, targetRoom, getRoomName(targetFloor, targetRoom));
    printCost(deltaEnergy, deltaTime);
    if (emergencyTrip) std::printf("      Emergency trips left: %d\n", emergencyTripsLeft);
    return true;
}

// Current room ko check karna aur wahan ke clues dhoondna
bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score) {
    if (!isValidRoom(currentFloor, currentRoom)) {
        printRejected("Invalid room.");
        return false;
    }

    std::printf("\n  You search F%d-R%d %s carefully...\n", currentFloor, currentRoom,
                getRoomName(currentFloor, currentRoom));

    const char* list = roomEntities[currentFloor - 1][currentRoom - 1];
    bool foundClue = false;

    // Room mein mojood items ko check karna
    for (int i = 0; i < entityCount; i++) {
        int objective = -1;

        if (list[i] == ENT_CLUE_4) objective = OBJ_CLUE_4;
        else if (list[i] == ENT_CLUE_2) objective = OBJ_CLUE_2;
        else if (list[i] == ENT_CLUE_7) objective = OBJ_CLUE_7;

        if (objective < 0) continue;

        foundClue = true;

        // Agar clue pehle nahi mila to usay save aur score add karna
        if (!objectives[objective]) {
            objectives[objective] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            std::printf("  You found clue digit %c!  (+%d score)\n", list[i], SCORE_CLUE_FOUND);
        } else {
            std::printf("  Clue digit %c is written here (you already noted it).\n", list[i]);
        }
    }

    if (!foundClue) std::cout << "  You find no clue digits here.\n";

    // Room inspect karne par energy aur time use hota hai
    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    printCost(COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    return true;
}

// Emergency card collect hone par trips baad mein caller set karta hai
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES]) {
    if (!isValidRoom(currentFloor, currentRoom)) {
        printRejected("Invalid room.");
        return false;
    }

    // Is room ke items ki list lena
    char* list = roomEntities[currentFloor - 1][currentRoom - 1];

    // Check karna ke item room mein hai bhi ya nahi
    if (findEntityInList(list, entityCount, itemSymbol) < 0) {
        char message[MAX_LINE_LEN];
        std::snprintf(message, sizeof(message), "There is no %s in this room.", getEntityName(itemSymbol));
        printRejected(message);
        return false;
    }

    // Kuch items collect nahi kiye ja sakte
    if (!isCollectibleEntity(itemSymbol)) {
        char message[MAX_LINE_LEN];
        std::snprintf(message, sizeof(message), "The %s cannot be picked up (%s).",
                      getEntityName(itemSymbol), getEntityHint(itemSymbol));
        printRejected(message);
        return false;
    }

    // Ye items inventory mein nahi jate, foran use ho jate hain
    bool consumedAtOnce = (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                           itemSymbol == ENT_OBSERVATION_TOKEN);

    if (!consumedAtOnce && inventoryCount >= MAX_INVENTORY_CAPACITY) {
        printRejected("Your inventory is full.");
        return false;
    }

    // Energy Pack use karne se energy barhti hai
    if (itemSymbol == ENT_ENERGY_PACK) {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        std::printf("\n  You use an Energy Pack: +%d Energy (maximum %d).\n", BONUS_ENERGY_PACK, MAX_ENERGY);
        printCost(BONUS_ENERGY_PACK, 0);

    // Emergency Toolkit se bhi energy milti hai
    } else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        std::printf("\n  You use the Emergency Toolkit: +%d Energy (maximum %d).\n", BONUS_EMERGENCY_TOOLKIT, MAX_ENERGY);
        printCost(BONUS_EMERGENCY_TOOLKIT, 0);

    // Observation Token se extra time milta hai
    } else if (itemSymbol == ENT_OBSERVATION_TOKEN) {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        std::printf("\n  You use the Observation Token: +%d Time (maximum %d). It is single use.\n",
                    BONUS_OBSERVATION_TOKEN, MAX_TIME);
        printCost(0, BONUS_OBSERVATION_TOKEN);

    } else {
        // Baqi items inventory mein add karna
        addItem(inventory, inventoryCount, itemSymbol);
        applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
        std::printf("\n  You pick up the %s.\n", getEntityName(itemSymbol));

        // Item ke hisaab se objectives aur score update karna
        if (itemSymbol == ENT_MASTER_KEY) {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
            std::printf("      +%d score (Master Key). It opens the locked door F3-R1 <-> F3-R2.\n", SCORE_KEY_COLLECT);

        } else if (itemSymbol == ENT_FUSE) {
            objectives[OBJ_FUSE_COLLECTED] = true;
            std::cout << "      Carry it to the Control Panel in F3-R4 and use it.\n";

        } else if (itemSymbol == ENT_LIFT_PASS) {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
            updateLiftStatus(objectives);
            std::printf("      +%d score (Lift Pass).%s\n", SCORE_LIFT_PASS,
                        objectives[OBJ_LIFT2_ACTIVE] ? " Lift 2 is now ONLINE!" : "");

        } else if (itemSymbol == ENT_EMERGENCY_CARD) {
            std::printf("      It allows up to %d emergency Lift 2 trips before the lift is repaired.\n",
                        EMERGENCY_TRIPS_GRANTED);

        } else if (itemSymbol == ENT_CAT_CARRIER) {
            objectives[OBJ_CAT_CARRIER] = true;
            std::cout << "      Take it to the cat in F3-R3 and use it.\n";
        }

        printCost(COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    }

    // Item room se remove ho jayega kyun ke player ne le liya hai
    removeEntityFromList(list, entityCount, itemSymbol);
    return true;
}

// Inventory mein mojood item ko use karna
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES]) {
    // Pehle check karna ke player ke paas item hai ya nahi
    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        char message[MAX_LINE_LEN];
        std::snprintf(message, sizeof(message), "You are not carrying the %s.",
                      itemSymbol == ENT_CABINET_TRAIN_KEY ? "Train Key" : getEntityName(itemSymbol));
        printRejected(message);
        return false;
    }

    // Fuse sirf Control Panel par install ho sakta hai
    if (itemSymbol == ENT_FUSE) {
        if (currentFloor != 3 || currentRoom != 4) {
            printRejected("The Fuse must be installed at the Control Panel in F3-R4 (Control Room).");
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score)) {
            printRejected("The Fuse cannot be installed right now.");
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        std::printf("\n  You install the Fuse in the Control Panel.  +%d score\n", SCORE_INSTALL_FUSE);

        if (objectives[OBJ_LIFT2_ACTIVE]) std::cout << "      Lift 2 is now ONLINE (Fuse installed + Lift Pass).\n";
        else std::cout << "      Collect the Lift Pass here (F3-R4) to finish repairing Lift 2.\n";

        printCost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    // Medical Kit injured passenger ke liye use hoti hai
    if (itemSymbol == ENT_MEDICAL_KIT) {
        if (currentFloor != 4 || currentRoom != 1) {
            printRejected("The injured passenger is in F4-R1 (First Aid Station).");
            return false;
        }

        if (objectives[OBJ_PASSENGER_RESCUED]) {
            printRejected("The passenger is already rescued.");
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        std::printf("\n  You treat the injured passenger with the Medical Kit. Passenger rescued!  +%d score\n",
                    SCORE_RESCUE_PASSENGER);
        printCost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    // Cat Carrier ko cat ko safe karne ke liye use karna
    if (itemSymbol == ENT_CAT_CARRIER) {
        if (currentFloor != 3 || currentRoom != 3) {
            printRejected("The stranded cat is in F3-R3 (Animal Room).");
            return false;
        }

        if (objectives[OBJ_CAT_SECURED]) {
            printRejected("The cat is already secured.");
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        std::printf("\n  You gently place the cat in the Cat Carrier. Cat secured!  +%d score\n", SCORE_SECURE_CAT);
        printCost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    // Train Key se train start karni hai
    if (itemSymbol == ENT_CABINET_TRAIN_KEY) {
        if (currentFloor != 5 || currentRoom != 2) {
            printRejected("The train is at the Train Boarding Platform, F5-R2.");
            return false;
        }

        // Passenger aur cat dono rescue hone chahiye
        if (!objectives[OBJ_PASSENGER_RESCUED]) {
            printRejected("The train cannot leave yet: the injured passenger is not rescued.");
            return false;
        }

        if (!objectives[OBJ_CAT_SECURED]) {
            printRejected("The train cannot leave yet: the cat is not secured.");
            return false;
        }

        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);

        std::printf("\n  You start the train with the Train Key and board with the passenger and the cat!\n"
                    "      Train prepared and boarded: +%d score\n"
                    "      Mission victory bonus:      +%d score\n", SCORE_PREPARE_TRAIN, SCORE_MISSION_VICTORY);

        printCost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        return true;
    }

    // Agar item kisi kaam ka nahi hai to ye message show hoga
    char message[MAX_LINE_LEN];
    std::snprintf(message, sizeof(message),
                  "The %s cannot be used like that (keys, passes and cards work automatically).",
                  getEntityName(itemSymbol));
    printRejected(message);
    return false;
}

// Is function mein Train Key inventory mein add karne aur cost dene ka kaam caller karta hai
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount) {
    // Security Cabinet sirf F5-R1 mein hai
    if (currentFloor != 5 || currentRoom != 1) {
        printRejected("The Security Cabinet is in F5-R1 (Security Room).");
        return false;
    }

    char* list = roomEntities[4][0];

    // Check karna ke cabinet pehle se open to nahi
    if (objectives[OBJ_CABINET_UNLOCKED] || findEntityInList(list, entityCount, ENT_CABINET_TRAIN_KEY) < 0) {
        printRejected("The cabinet is already open.");
        return false;
    }

    // Teeno clues milna zaroori hain
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        printRejected("You have not found all three clue digits yet. Inspect more rooms.");
        return false;
    }

    // Enter kiya hua code sahi hai ya nahi
    if (!verifyCabinetCode(code, objectives)) {
        printRejected("Wrong code. The cabinet stays locked.");
        return false;
    }

    // Code sahi ho to cabinet open karna aur Train Key mil jayegi
    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    removeEntityFromList(list, entityCount, ENT_CABINET_TRAIN_KEY);

    std::printf("\n  The code is correct! The Security Cabinet opens.  +%d score\n"
                "      You take the Train Key.                           +%d score\n",
                SCORE_CABINET_UNLOCK, SCORE_TRAIN_KEY);
    return true;
}

// Check karna ke game khatam karna hai ya abhi chal sakti hai
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) return true;
    return energy <= 0 || time <= 0;
}

// ===========================================================================
// User ki command ko words mein divide karna
// ===========================================================================

// Input ko verb aur arguments mein divide karna
static void parseCommandLine(const char* text, char* verb, char* arg1, char* arg2, int& argCount) {
    verb[0] = '\0';
    arg1[0] = '\0';
    arg2[0] = '\0';
    argCount = 0;

    const char* p = text;
    int wordNumber = 0;

    while (*p != '\0') {
        // Extra spaces ko skip karna
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (*p == '\0') break;

        char word[MAX_NAME_LEN];
        int len = 0;

        // Ek word read karna
        while (*p != '\0' && *p != ' ' && *p != '\t' && *p != '\r' && *p != '\n') {
            if (len < MAX_NAME_LEN - 1) word[len++] = *p;
            p++;
        }

        word[len] = '\0';
        toLowerCase(word);

        // Pehla word command hai aur baqi arguments hain
        if (wordNumber == 0) copyString(verb, word, MAX_NAME_LEN);
        else if (wordNumber == 1) copyString(arg1, word, MAX_NAME_LEN);
        else if (wordNumber == 2) copyString(arg2, word, MAX_NAME_LEN);

        wordNumber++;
    }

    argCount = (wordNumber > 0) ? wordNumber - 1 : 0;
}

// Item ka naam read karke uska symbol find karna
static char resolveItemSymbol(const char* arg1, const char* arg2, int argCount) {
    if (argCount == 1) return findItemSymbol(arg1);

    // Agar item ka naam do words ka hai to dono ko join karna
    if (argCount == 2) {
        char joined[MAX_NAME_LEN];
        copyString(joined, arg1, MAX_NAME_LEN);

        int length = (int)std::strlen(joined);
        int i = 0;

        while (arg2[i] != '\0' && length < MAX_NAME_LEN - 1) joined[length++] = arg2[i++];
        joined[length] = '\0';

        return findItemSymbol(joined);
    }

    return '\0';
}

// ===========================================================================
// Game ki screens show karna
// ===========================================================================

// Dashboard, room details aur objectives screen par show karna
static void showScreen(int floor, int room, int energy, int time, int score,
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int tripsLeft, const bool objectives[NUM_OBJECTIVES],
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    renderDashboard(floor, room, energy, time, score, inventory, inventoryCount, tripsLeft);
    renderLiftStatus(objectives, tripsLeft);
    renderRoomDetails(floor, room, roomEntities, entityCounts[floor - 1][room - 1]);
    renderAsciiBuilding(floor, room);
    printClueNotebook(objectives);
    renderObjectivesChecklist(objectives);
    renderCommandHelp(false);
}

// Player se starting room lena jab tak wo sahi room enter na kare
static bool chooseStartRoom(int& floor, int& room, char* input,
                            const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    while (true) {
        std::cout << "\n  Choose your starting room.\n"
                  << "  Type floor and room, for example  4 2   or   F4-R2   (floors 1-5, rooms 1-4).\n"
                  << "  Any room that you can move out of is allowed (the mission may not be winnable from every room).\n"
                  << "  Start room> " << std::flush;

        if (!readInputLine(input, MAX_LINE_LEN)) return false;
        if (input[0] == '\0') continue;

        char verb[MAX_NAME_LEN], arg1[MAX_NAME_LEN], arg2[MAX_NAME_LEN];
        int argCount = 0;
        parseCommandLine(input, verb, arg1, arg2, argCount);

        int f = 0;
        int r = 0;
        bool parsed = false;

        // Floor aur room number read karna
        if (argCount == 1 && parseIntStrict(verb, f) && parseIntStrict(arg1, r)) parsed = true;
        else if (argCount == 0 && parseRoomLabel(verb, f, r)) parsed = true;

        if (!parsed) {
            printRejected("Please type two numbers (floor room) or a label like F4-R2.");
            continue;
        }

        // Check karna ke selected room se bahar jane ka rasta hai
        if (!validateStartingRoom(f, r, horizontalConn)) {
            printRejected("That is not a valid start room (floor 1-5, room 1-4, and it must have a way out: door, window, stairs or lift).");
            continue;
        }

        floor = f;
        room = r;

        std::printf("\n  Starting room accepted: F%d-R%d %s  (%d of %d rooms can be reached from here)\n",
                    floor, room, getRoomName(floor, room),
                    countReachableRooms(floor, room, horizontalConn), TOTAL_ROOMS);
        return true;
    }
}

// ===========================================================================
// Game ka main loop
// ===========================================================================

// Game ko start karna aur player ki commands ko handle karna
void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    setViewerConnections(horizontalConn);

    // Audit log start karna
    if (!auditLogInit()) {
        std::cerr << "Warning: not enough memory for the session audit. The summary will have no command table.\n";
    }

    // User ki input store karne ke liye memory lena
    char* input = new (std::nothrow) char[MAX_LINE_LEN];

    if (input == nullptr) {
        std::cerr << "Error: out of memory.\n";
        auditLogFree();
        return;
    }

    clearScreen();

    // ---------------- Start menu ----------------
    bool started = false;
    bool inputEnded = false;

    // Jab tak game start nahi hoti menu show karte rehna
    while (!started && !inputEnded) {
        std::cout << "\n  1) New game\n  2) Load saved game (" << SAVE_FILE_PATH << ")\n  3) Quit\n  Choose> " << std::flush;

        if (!readInputLine(input, MAX_LINE_LEN)) {
            inputEnded = true;
            break;
        }

        char choice[MAX_NAME_LEN];
        copyString(choice, input, MAX_NAME_LEN);
        toLowerCase(choice);

        // New game start karna
        if (stringEquals(choice, "1") || stringEquals(choice, "new") || stringEquals(choice, "n")) {
            if (playerFloor == 0 || playerRoom == 0) {
                // Agar starting room set nahi hai to player se select karwana
                if (!chooseStartRoom(playerFloor, playerRoom, input, horizontalConn)) {
                    inputEnded = true;
                    break;
                }
            } else if (!validateStartingRoom(playerFloor, playerRoom, horizontalConn)) {
                std::cerr << "Error: the start room in initial-state.txt is not valid.\n";
                delete[] input;
                auditLogFree();
                return;
            }

            started = true;

        // Saved game load karna
        } else if (stringEquals(choice, "2") || stringEquals(choice, "load") || stringEquals(choice, "l")) {
            if (loadGameStateFromFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score,
                                      inventory, inventoryCount, objectives, emergencyTripsLeft,
                                      roomEntities, entityCounts)) {
                std::cout << "\n  Saved game loaded.\n";
                auditLogRecord("(menu) load saved game", true, energy, time, score);
                started = true;
            } else {
                printRejected("No usable saved game: the file is missing, damaged or not a Last Train save.");
            }

        // Game band karna
        } else if (stringEquals(choice, "3") || stringEquals(choice, "quit") || stringEquals(choice, "q")) {
            std::cout << "\n  Goodbye.\n";
            delete[] input;
            auditLogFree();
            return;

        } else {
            printRejected("Please type 1, 2 or 3.");
        }
    }

    // Agar game start hone se pehle input khatam ho jaye
    if (!started) {
        delete[] input;
        auditLogFree();
        return;
    }

    // ---------------- Game loop ----------------
    showScreen(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
               emergencyTripsLeft, objectives, roomEntities, entityCounts);

    bool quitRequested = false;
    bool gameOver = checkEndConditions(energy, time, objectives);

    // Jab tak game over ya quit nahi hoti commands leta rehna
    while (!gameOver && !quitRequested) {
        std::cout << "\n  Command> " << std::flush;

        if (!readInputLine(input, MAX_LINE_LEN)) {
            inputEnded = true;
            break;
        }

        if (input[0] == '\0') continue;

        char verb[MAX_NAME_LEN], arg1[MAX_NAME_LEN], arg2[MAX_NAME_LEN];
        int argCount = 0;
        parseCommandLine(input, verb, arg1, arg2, argCount);

        bool accepted = false;

        // Player ki command ke mutabiq kaam karna
        if (stringEquals(verb, "move") || stringEquals(verb, "go")) {
            int targetFloor = 0;
            int targetRoom = 0;
            bool parsed = false;

            if (argCount == 2) parsed = parseIntStrict(arg1, targetFloor) && parseIntStrict(arg2, targetRoom);
            else if (argCount == 1) parsed = parseRoomLabel(arg1, targetFloor, targetRoom);

            if (!parsed) {
                printRejected("Usage: move <floor> <room>   (example: move 2 1)   or   move F2-R1");
            } else {
                accepted = handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom, energy, time,
                                             horizontalConn, inventory, inventoryCount, emergencyTripsLeft,
                                             objectives[OBJ_LIFT2_ACTIVE]);
            }

        // Room ko inspect karna
        } else if (stringEquals(verb, "inspect") || stringEquals(verb, "look") || stringEquals(verb, "search")) {
            if (argCount != 0) {
                printRejected("Usage: inspect   (it takes no extra words)");
            } else {
                accepted = handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
                                                entityCounts[playerFloor - 1][playerRoom - 1], objectives, score);
            }

        // Room se item collect karna
        } else if (stringEquals(verb, "collect") || stringEquals(verb, "take") ||
                   stringEquals(verb, "get") || stringEquals(verb, "pickup")) {
            char symbol = resolveItemSymbol(arg1, arg2, argCount);

            if (argCount < 1 || argCount > 2) {
                printRejected("Usage: collect <item>   (example: collect key)");
            } else if (symbol == '\0') {
                printRejected("I do not know that item. Look at the list in 'In this room' or type help.");
            } else {
                accepted = handleCollectCommand(symbol, playerFloor, playerRoom, energy, time, score, roomEntities,
                                                entityCounts[playerFloor - 1][playerRoom - 1],
                                                inventory, inventoryCount, objectives);

                // Emergency Card milne par trips bhi mil jati hain
                if (accepted && symbol == ENT_EMERGENCY_CARD) emergencyTripsLeft = EMERGENCY_TRIPS_GRANTED;
            }

        // Inventory se item use karna
        } else if (stringEquals(verb, "use")) {
            char symbol = resolveItemSymbol(arg1, arg2, argCount);

            if (argCount < 1 || argCount > 2) {
                printRejected("Usage: use <item>   (example: use fuse)");
            } else if (symbol == '\0') {
                printRejected("I do not know that item. Type help to see the item words.");
            } else {
                accepted = handleUseCommand(symbol, playerFloor, playerRoom, energy, time, score,
                                            inventory, inventoryCount, objectives);

                // Passenger rescue ya cat secure hone par unko room ki list se hata dena
                if (accepted && symbol == ENT_MEDICAL_KIT) {
                    removeEntityFromList(roomEntities[3][0], entityCounts[3][0], ENT_PASSENGER);
                } else if (accepted && symbol == ENT_CAT_CARRIER) {
                    removeEntityFromList(roomEntities[2][2], entityCounts[2][2], ENT_CAT);
                }
            }

        // Train mein board karna
        } else if (stringEquals(verb, "board")) {
            if (argCount != 0) {
                printRejected("Usage: board   (it takes no extra words)");
            } else {
                accepted = handleUseCommand(ENT_CABINET_TRAIN_KEY, playerFloor, playerRoom, energy, time, score,
                                            inventory, inventoryCount, objectives);
            }

        // Security Cabinet ka code enter karna
        } else if (stringEquals(verb, "unlock") || stringEquals(verb, "code")) {
            if (argCount != 1) {
                printRejected("Usage: unlock <code>   (3 digits, example: unlock 123)");
            } else if (inventoryCount >= MAX_INVENTORY_CAPACITY) {
                printRejected("Your inventory is full, you could not carry the Train Key.");
            } else {
                accepted = handleUnlockCabinetCommand(arg1, playerFloor, playerRoom, objectives, score,
                                                      roomEntities, entityCounts[4][0]);

                // Code sahi ho to Train Key inventory mein add karna
                if (accepted) {
                    addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                    printCost(COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }

        // Game save karna
        } else if (stringEquals(verb, "save")) {
            if (saveGameStateToFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score, inventory,
                                    inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
                std::cout << "\n  Game saved to " << SAVE_FILE_PATH << " (free action).\n";
                accepted = true;
            } else {
                printRejected("The game could not be saved.");
            }

        // Saved game load karna
        } else if (stringEquals(verb, "load")) {
            if (loadGameStateFromFile(SAVE_FILE_PATH, playerFloor, playerRoom, energy, time, score, inventory,
                                      inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
                std::cout << "\n  Saved game loaded (free action).\n";
                accepted = true;
            } else {
                printRejected("The saved game could not be loaded (missing, damaged or not a Last Train save). The current game is unchanged.");
            }

        // Help show karna
        } else if (stringEquals(verb, "help") || stringEquals(verb, "?")) {
            renderCommandHelp(true);
            accepted = true;

        // Map ya status refresh karna
        } else if (stringEquals(verb, "map") || stringEquals(verb, "status")) {
            std::cout << "\n  (screen refreshed)\n";
            accepted = true;

        // Game se bahar nikalna
        } else if (stringEquals(verb, "quit") || stringEquals(verb, "exit")) {
            std::cout << "\n  Ending the session. (Use 'save' first next time if you want to continue later.)\n";
            accepted = true;
            quitRequested = true;

        } else {
            printRejected("Unknown command. Type help to see all commands.");
        }

        // Har command ka record save karna
        auditLogRecord(input, accepted, energy, time, score);

        // Check karna ke game khatam ho gayi hai ya nahi
        if (accepted && checkEndConditions(energy, time, objectives)) gameOver = true;

        // Successful action ke baad screen dobara show karna
        if (accepted && !gameOver && !quitRequested) {
            showScreen(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                       emergencyTripsLeft, objectives, roomEntities, entityCounts);
        }
    }

    // ---------------- Game khatam hone ke baad ----------------
    bool victory = objectives[OBJ_MISSION_WON];

    // Agar energy ya time khatam ho gaya aur mission win nahi hua
    if (!victory && (energy <= 0 || time <= 0)) objectives[OBJ_MISSION_FAILED] = true;

    std::cout << "\n";
    printHeader(victory ? "VICTORY - MISSION COMPLETE" :
                objectives[OBJ_MISSION_FAILED] ? "DEFEAT - MISSION FAILED" : "SESSION ENDED");

    if (!victory && objectives[OBJ_MISSION_FAILED]) {
        std::cout << (energy <= 0 ? "  You ran out of Energy.\n" : "  You ran out of Time.\n");
    }

    if (inputEnded) std::cout << "  (the input ended)\n";

    std::printf("  Final score: %d / %d    Energy left: %d    Time left: %d\n", score, MAX_SCORE, energy, time);

    // Game ka final summary report banana
    setSummaryContext(playerFloor, playerRoom, inventory, inventoryCount, emergencyTripsLeft);
    writeGameSummaryReport(SUMMARY_FILE_PATH, score, energy, time, objectives, victory);
    std::cout << "  Summary written to " << SUMMARY_FILE_PATH << "\n";

    // Jo memory li thi usay free karna aur audit log close karna
    delete[] input;
    auditLogFree();
}