#ifndef PHYSICS_H
#define PHYSICS_H

#include "state.h"

// Movement validation, connectivity & resource adjustments
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType);

bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational);

void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime);
void applyScoreDelta(int& score, int deltaScore);

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol);
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol);
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol);

// ---- Extra helpers ----
bool isValidRoom(int floor, int room);                          // floor 1..5, room 1..4
bool getMoveCost(char connType, int& energyDelta, int& timeDelta);

// Room item lists are plain char arrays; these work on one room's list through a pointer.
int  findEntityInList(const char* list, int count, char symbol);   // index or -1
bool removeEntityFromList(char* list, int& count, char symbol);    // removes the first match

// Lift 2 becomes active when the Fuse is installed AND the Lift Pass is collected.
void updateLiftStatus(bool objectives[NUM_OBJECTIVES]);

#endif // PHYSICS_H
