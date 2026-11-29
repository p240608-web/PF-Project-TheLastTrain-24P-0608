#ifndef STATE_H
#define STATE_H

#include "config.h"

// Connection Type Constants (Stored in char or int 2D matrices)
const char CONN_NONE        = ' ';
const char CONN_DOOR        = 'D'; // Ordinary door
const char CONN_WINDOW      = 'W'; // Window traversal
const char CONN_LOCKED_DOOR = 'L'; // Locked door (requires Master Key)
const char CONN_SOLID_WALL  = '#'; // Wall partition (impassable)
const char CONN_STAIRS      = 'S'; // Staircase between floors (S1, S2, S3)
const char CONN_LIFT1       = '1'; // Lift 1 (Floors 1 and 2)
const char CONN_LIFT2       = '2'; // Lift 2 (Floors 2, 4 and 5)

// Entity / Item Character Symbols (Stored in 2D/3D char arrays)
const char ENT_NONE             = ' ';
const char ENT_MASTER_KEY       = '<'; // Master Key
const char ENT_ENERGY_PACK      = ')'; // Energy Pack
const char ENT_EMERGENCY_TOOLKIT= '\\';// Emergency Toolkit
const char ENT_CLUE_4           = '4'; // Clue Digit 4
const char ENT_FUSE             = '*'; // Fuse
const char ENT_CAT              = '~'; // Stranded Cat
const char ENT_CONTROL_PANEL    = ';'; // Control Panel Terminal
const char ENT_LIFT_PASS        = '('; // Lift Pass
const char ENT_PASSENGER        = '!'; // Stranded Passenger
const char ENT_MEDICAL_KIT      = '%'; // Medical Kit
const char ENT_EMERGENCY_CARD   = '$'; // Emergency Access Card
const char ENT_CLUE_2           = '2'; // Clue Digit 2
const char ENT_CLUE_7           = '7'; // Clue Digit 7
const char ENT_CABINET_TRAIN_KEY= '^'; // Cabinet (in a room) / Train Key (in inventory)
const char ENT_CAT_CARRIER      = '@'; // Cat Carrier
const char ENT_OBSERVATION_TOKEN= '&'; // Observation Token

// Index Constants for Parallel Objective Booleans
const int OBJ_MASTER_KEY        = 0;
const int OBJ_CLUE_4            = 1;
const int OBJ_CLUE_2            = 2;
const int OBJ_CLUE_7            = 3;
const int OBJ_CABINET_UNLOCKED  = 4;
const int OBJ_TRAIN_KEY         = 5;
const int OBJ_FUSE_COLLECTED    = 6;
const int OBJ_FUSE_INSTALLED    = 7;
const int OBJ_LIFT_PASS         = 8;
const int OBJ_LIFT2_ACTIVE      = 9;
const int OBJ_PASSENGER_RESCUED = 10;
const int OBJ_CAT_CARRIER       = 11;
const int OBJ_CAT_SECURED       = 12;
const int OBJ_TRAIN_PREPARED    = 13;
const int OBJ_MISSION_WON       = 14;
const int OBJ_MISSION_FAILED    = 15;
const int NUM_OBJECTIVES        = 16;

// ---------------------------------------------------------------------------
// Simple structs (plain data, no classes, no member functions)
// ---------------------------------------------------------------------------

// A room position. Floor 1..5 and room 1..4 (the same numbers the player types).
struct RoomPos {
    int floor;
    int room;
};

// One typed command, split into words:  "use medical kit"  ->  verb="use", arg1="medical", arg2="kit"
struct Command {
    char verb[MAX_NAME_LEN];
    char arg1[MAX_NAME_LEN];
    char arg2[MAX_NAME_LEN];
    int  argCount;      // number of words after the verb (0, 1, 2 or more)
};

// One line of the session audit (stored in a dynamically allocated array, see logger.cpp)
struct AuditEntry {
    int  step;                    // 1, 2, 3 ... in the order typed
    char text[MAX_NAME_LEN * 2];  // the command as typed (cut if too long)
    bool accepted;                // true = executed, false = rejected (no cost)
    int  energy;                  // resources AFTER the command
    int  time;
    int  score;
};

#endif // STATE_H
