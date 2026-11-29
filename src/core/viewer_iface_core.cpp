#include "viewer_iface.h"
#include "level.h"
#include "physics.h"
#include "util.h"
#include <cstdio>
#include <cstring>
#include <iostream>

// Terminal par game ka view aur cheezein show karne ke functions

// Har floor ke rooms ke darmiyan connections save karna
static char g_connections[NUM_FLOORS][ROOMS_PER_FLOOR - 1];

void setViewerConnections(const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) {
            g_connections[f][c] = horizontalConn[f][c];
        }
    }
}

// Screen par progress bar show karna
static void printBar(int value, int maxValue) {
    const int width = 20;
    int filled = (maxValue > 0) ? (value * width) / maxValue : 0;
    if (filled < 0) filled = 0;
    if (filled > width) filled = width;

    std::cout << "[";
    for (int i = 0; i < width; i++) {
        std::cout << (i < filled ? '#' : '.');
    }
    std::cout << "]";
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    (void)emergencyTripsLeft;
    std::cout << "\n";
    printHeader("THE LAST TRAIN");
    std::printf("  Location : F%d-R%d  %s   (Floor %d, Room %d)\n", playerFloor, playerRoom,
                getRoomName(playerFloor, playerRoom), playerFloor, playerRoom);

    std::cout << "  Energy   : ";
    printBar(energy, MAX_ENERGY);
    std::printf(" %3d/%d%s\n", energy, MAX_ENERGY, energy <= 15 ? "   <-- LOW!" : "");

    std::cout << "  Time     : ";
    printBar(time, MAX_TIME);
    std::printf(" %3d/%d%s\n", time, MAX_TIME, time <= 10 ? "   <-- LOW!" : "");

    std::printf("  Score    : %d / %d\n", score, MAX_SCORE);

    std::cout << "  Inventory: ";
    if (inventoryCount <= 0) std::cout << "(empty)";
    for (int i = 0; i < inventoryCount; i++) {
        const char* name = (inventory[i] == ENT_CABINET_TRAIN_KEY) ? "Train Key" : getEntityName(inventory[i]);
        std::printf("%s[%d] %s", i > 0 ? "  " : "", i + 1, name);
    }
    std::printf("   (%d/%d slots)\n", inventoryCount, MAX_INVENTORY_CAPACITY);
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    std::printf("\n  ---- In this room: F%d-R%d %s ----\n", floor, room, getRoomName(floor, room));
    if (!isValidRoom(floor, room) || entityCount <= 0) {
        std::cout << "    (nothing of interest here)\n";
        return;
    }

    // Is room mein mojood items ki list lena
    const char* list = roomEntities[floor - 1][room - 1];
    for (int i = 0; i < entityCount; i++) {
        std::printf("    - %-28s [%c]  %s\n", getEntityName(list[i]), list[i], getEntityHint(list[i]));
    }
}

// ---------------------------------------------------------------------------
// Building ka map show karna
// ---------------------------------------------------------------------------

// Rooms ke darmiyan connection ke hisaab se text return karna
static const char* connectorText(char link) {
    switch (link) {
        case CONN_DOOR:        return "  D  ";
        case CONN_WINDOW:      return "  W  ";
        case CONN_LOCKED_DOOR: return "  L  ";
        case CONN_SOLID_WALL:  return "  #  ";
        case CONN_LIFT1:       return " L1  ";
        default:               return "     ";
    }
}

void renderAsciiBuilding(int playerFloor, int playerRoom) {
    std::cout << "\n  ---- Building map ----   <F#-R#> = you are here";

    // Map ko upar wale floor se neeche ki taraf show karna
    for (int f = NUM_FLOORS; f >= 1; f--) {
        std::printf("\n  F%d ", f);
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            bool here = (f == playerFloor && r == playerRoom);
            std::printf("%cF%d-R%d%c", here ? '<' : '[', f, r, here ? '>' : ']');

            if (r < ROOMS_PER_FLOOR) {
                std::cout << connectorText(g_connections[f - 1][r - 1]);
            }
        }

        // Lift 2 ki position show karna
        if (f == 5 || f == 4 || f == 2) std::cout << "  [L2]";
        else if (f == 3) std::cout << "  ....";

        std::cout << "\n";

        if (f > 1) {
            std::cout << "     ";

            const char* stairs = "       ";
            if (f == 5) stairs = "  S3   ";
            else if (f == 3) stairs = "  S2   ";
            else if (f == 2) stairs = "  S1   ";

            std::cout << stairs;

            // Lift 2 ke column ke sath spacing set karna
            for (int s = 0; s < 36; s++) {
                std::cout << ' ';
            }

            if (f == 5) std::cout << "   |";
            else if (f == 4 || f == 3) std::cout << "   .";

            std::cout << "\n";
        }
    }

    // Map mein use hone wale signs ka matlab batana
    std::cout << "  D door   W window   L locked door (Master Key)   # solid wall\n";
    std::cout << "  S1 F1-R1/F2-R1   S2 F2-R1/F3-R1   S3 F4-R1/F5-R1   (stairs)\n";
    std::cout << "  L1 = Lift 1 (F1<->F2, rooms R2/R3)   [L2] = Lift 2 (F2-R4, F4-R4, F5-R4)\n";
}

// ---------------------------------------------------------------------------
// Objectives ki checklist show karna
// ---------------------------------------------------------------------------

void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]) {
    std::cout << "\n  ---- Objective checklist ----\n";
    const int shown = NUM_OBJECTIVES - 1;
    const int leftCount = (shown + 1) / 2;

    // Objectives ko do columns mein show karna
    for (int i = 0; i < leftCount; i++) {
        char left[96];
        char right[96];

        int leftPoints = getObjectiveScore(i);
        char leftPts[12] = "";

        if (leftPoints > 0) std::snprintf(leftPts, sizeof(leftPts), "+%d", leftPoints);
        std::snprintf(left, sizeof(left), "[%c] %-27s%4s", objectives[i] ? 'x' : ' ', getObjectiveLabel(i), leftPts);

        right[0] = '\0';
        int j = i + leftCount;

        if (j < shown) {
            char rightPts[12] = "";

            if (getObjectiveScore(j) > 0) std::snprintf(rightPts, sizeof(rightPts), "+%d", getObjectiveScore(j));
            std::snprintf(right, sizeof(right), "[%c] %-27s%4s", objectives[j] ? 'x' : ' ', getObjectiveLabel(j), rightPts);
        }

        std::printf("  %s   %s\n", left, right);
    }
}

void renderLiftStatus(const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft) {
    std::cout << "\n  Lift 1: working     Lift 2: ";

    // Check karna ke Lift 2 repair hui hai ya nahi
    if (objectives[OBJ_LIFT2_ACTIVE]) {
        std::cout << "ONLINE (repaired)";
    } else {
        std::cout << "OFFLINE (needs Fuse at F3-R4 + Lift Pass)";
    }

    std::printf("     Emergency trips left: %d\n", emergencyTripsLeft);
}

void renderCommandHelp(bool fullHelp) {
    // Agar full help nahi chahiye to sirf short commands show karna
    if (!fullHelp) {
        std::cout << "\n  Commands: move <floor> <room> | inspect | collect <item> | use <item> | unlock <code>\n"
                  << "            save | load | help | quit\n";
        return;
    }

    printHeader("COMMAND HELP");

    // Game ke tamam commands aur unka use show karna
    std::cout <<
        "  move <floor> <room>   Go to a connected room.   Examples:  move 4 1   or   move F4-R1\n"
        "                        (door/stairs -2 Energy -1 Time, window -3/-2, lift -4/-3)\n"
        "  inspect               Search this room for clue digits (-1 Energy, -1 Time)\n"
        "  collect <item>        Pick up an item here      Examples:  collect key   collect medkit\n"
        "                        (every pickup costs -1 Energy, -1 Time, also for the three used-at-once items:\n"
        "                         Energy Pack +25 Energy, Emergency Toolkit +15 Energy, Observation Token +15 Time)\n"
        "  use <item>            Use a carried item        Examples:  use fuse   use medkit   use carrier\n"
        "                        use trainkey   (at the Train Boarding Platform F5-R2)   (-1/-1)\n"
        "  unlock <code>         Enter the 3-digit cabinet code in F5-R1   Example:  unlock 123\n"
        "  board                 Same as: use trainkey\n"
        "  save                  Save the game to ./out/savegame.txt  (free)\n"
        "  load                  Load the saved game                  (free)\n"
        "  map / help / quit     Show the map again / this help / end the session\n"
        "\n"
        "  Item words: key, pack, toolkit, fuse, pass, medkit, card, carrier, token, trainkey\n"
        "  Invalid or rejected commands cost NO Energy and NO Time.\n";
}