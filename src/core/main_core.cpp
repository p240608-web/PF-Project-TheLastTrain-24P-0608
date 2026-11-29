#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>

using namespace std;

int main()
{
    // Player ki starting wali values set kar rahe hain
    int playerFloor = 1;
    int playerRoom = 1;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;

    // Inventory mein abhi koi item nahi hai
    char inventory[MAX_INVENTORY_CAPACITY] = {0};
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Abhi koi objective complete nahi hua
    bool objectives[NUM_OBJECTIVES] = {false};

    // Building ke rooms aur unke raste ka data yahan store hoga
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = {{0}};

    // Dono files ke naam aur paths rakh rahe hain
    const char* mapFile = MAP_FILE_PATH;
    const char* initStateFile = INITIAL_STATE_FILE_PATH;

    // Sab se pehle building ka map load karna hai
    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts))
    {
        cerr << "Error: Could not load " << mapFile << "\n";
        cerr << "Tip: run the program from the project root folder (the one that contains data/ and out/).\n";
        return 1;
    }

    // Ab initial state wali file se game ki values load kar lo
    if (!loadInitialState(initStateFile, playerFloor, playerRoom, energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft))
    {
        cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

    // Game start hone ka message screen par show karna
    cout << "===========================================\n";
    cout << " THE LAST TRAIN - SIMULATION INITIALIZED   \n";
    cout << "===========================================\n";

    // Ab actual game simulation start kar do
    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);

    return 0;
}