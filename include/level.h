#ifndef LEVEL_H
#define LEVEL_H

#include "state.h"

// Building & Level Parsing using primitive parallel arrays
bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft);

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);

const char* getEntityName(char entitySymbol);

// ---- Extra helpers (lookup tables and reachability) ----
const char* getEntityHint(char entitySymbol);          // short "what to do with it" text
bool isCollectibleEntity(char entitySymbol);           // can the 'collect' command pick it up?
bool isKnownEntity(char entitySymbol);                 // is it one of the 16 map symbols?
char findItemSymbol(const char* word);                 // "medkit" -> '%'   ('\0' if unknown)
bool parseRoomLabel(const char* text, int& floor, int& room);   // "F4-R2" -> 4, 2 (false if bad)
const char* getRoomName(int floor, int room);          // "Entrance Lobby" (floor/room are 1-based)
const char* getObjectiveLabel(int objectiveIndex);     // text used in checklist and summary
int  getObjectiveScore(int objectiveIndex);            // points shown in checklist (0 if none)
int  countReachableRooms(int startFloor, int startRoom,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]);

#endif // LEVEL_H
