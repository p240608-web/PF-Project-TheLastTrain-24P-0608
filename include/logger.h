#ifndef LOGGER_H
#define LOGGER_H

#include "state.h"

// State Persistence using primitive variables
bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]);

void writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory);

// ---- Session audit (dynamic array of AuditEntry, grows with new[] / delete[]) ----
bool auditLogInit();                                  // allocate the first block
void auditLogRecord(const char* commandText, bool accepted, int energy, int time, int score);
void auditLogFree();                                  // release the memory (safe to call twice)
int  auditLogCount();                                 // how many commands were recorded

// Extra facts for the summary (final room, inventory, trips) - set just before writing it.
void setSummaryContext(int floor, int room,
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int emergencyTripsLeft);

#endif // LOGGER_H
