#include "level.h"
#include "physics.h"
#include "util.h"
#include <cctype>
#include <cstring>
#include <fstream>
#include <iostream>
#include <new>

// yahan map ko simple arrays ki madad se read aur check kar rahe hain
static const char ENTITY_SYMBOLS[] = {
    ENT_MASTER_KEY, ENT_ENERGY_PACK, ENT_EMERGENCY_TOOLKIT, ENT_CLUE_4, ENT_FUSE, ENT_CAT,
    ENT_CONTROL_PANEL, ENT_LIFT_PASS, ENT_PASSENGER, ENT_MEDICAL_KIT, ENT_EMERGENCY_CARD,
    ENT_CLUE_2, ENT_CLUE_7, ENT_CABINET_TRAIN_KEY, ENT_CAT_CARRIER, ENT_OBSERVATION_TOKEN
};
static const char* const ENTITY_NAMES[] = {
    "Master Key", "Energy Pack", "Emergency Toolkit", "Clue Digit 4", "Fuse", "Stranded Cat",
    "Control Panel", "Lift Pass", "Injured Passenger", "Medical Kit", "Emergency Access Card",
    "Clue Digit 2", "Clue Digit 7", "Security Cabinet / Train Key", "Cat Carrier", "Observation Token"
};
// item ke sath room mein jo choti si hint show hoti hai
static const char* const ENTITY_HINTS[] = {
    "collect key", "collect pack  (+25 Energy)", "collect toolkit  (+15 Energy)",
    "inspect the room to read it", "collect fuse", "use carrier here to secure it",
    "use fuse here to repair Lift 2", "collect pass", "use medkit here to rescue", "collect medkit",
    "collect card  (3 emergency Lift 2 trips)", "inspect the room to read it",
    "inspect the room to read it", "unlock <code> opens it", "collect carrier", "collect token  (+15 Time)"
};
// player item ko in words se bhi search kar sakta hai
static const char* const ENTITY_ALIASES[] = {
    "key masterkey master", "pack energypack energy", "toolkit emergencytoolkit tool", "clue4", "fuse", "cat",
    "panel controlpanel", "pass liftpass lift", "passenger", "medkit medicalkit medical kit",
    "card accesscard emergencycard emergencyaccesscard access", "clue2", "clue7",
    "trainkey train cabinet", "carrier catcarrier", "token observationtoken observation"
};
// check karta hai ke collect command is item ko utha sakti hai ya nahi
static const bool ENTITY_COLLECTIBLE[] = {
    true, true, true, false, true, false, false, true, false, true, true, false, false, false, true, true
};
static const int ENTITY_TABLE_SIZE = (int)(sizeof(ENTITY_SYMBOLS) / sizeof(ENTITY_SYMBOLS[0]));

// har floor aur room ka naam yahan rakha hua hai
static const char* const ROOM_NAMES[NUM_FLOORS][ROOMS_PER_FLOOR] = {
    { "Entrance Lobby",     "Reception",              "Waiting Area",         "Utility Room"     },
    { "Lounge",             "Archive",                "Lab",                  "Meeting Room"     },
    { "Stairwell Annex",    "Security Vestibule",     "Animal Room",          "Control Room"     },
    { "First Aid Station",  "Medical Room",           "Maintenance Corridor", "Office"           },
    { "Security Room",      "Train Boarding Platform","Storage Room",         "Observation Deck" }
};

// objectives ke naam aur unke scores ki list
static const char* const OBJECTIVE_LABELS[NUM_OBJECTIVES] = {
    "Master Key collected",
    "Clue digit 4 found",
    "Clue digit 2 found",
    "Clue digit 7 found",
    "Security Cabinet unlocked",
    "Train Key obtained",
    "Fuse collected",
    "Fuse installed (F3-R4)",
    "Lift Pass collected",
    "Lift 2 repaired (Fuse+Pass)",
    "Passenger rescued",
    "Cat Carrier collected",
    "Cat secured",
    "Train prepared and boarded",
    "Mission victory",
    "Mission failed"
};

static const int OBJECTIVE_SCORES[NUM_OBJECTIVES] = {
    SCORE_KEY_COLLECT, SCORE_CLUE_FOUND, SCORE_CLUE_FOUND, SCORE_CLUE_FOUND,
    SCORE_CABINET_UNLOCK, SCORE_TRAIN_KEY, 0, SCORE_INSTALL_FUSE,
    SCORE_LIFT_PASS, 0, SCORE_RESCUE_PASSENGER, 0,
    SCORE_SECURE_CAT, SCORE_PREPARE_TRAIN, SCORE_MISSION_VICTORY, 0
};

static int findEntityIndex(char symbol) {
    for (int i = 0; i < ENTITY_TABLE_SIZE; i++) {
        if (ENTITY_SYMBOLS[i] == symbol) return i;
    }
    return -1;
}

const char* getEntityName(char entitySymbol) {
    int i = findEntityIndex(entitySymbol);
    return (i >= 0) ? ENTITY_NAMES[i] : "Unknown";
}

const char* getEntityHint(char entitySymbol) {
    int i = findEntityIndex(entitySymbol);
    return (i >= 0) ? ENTITY_HINTS[i] : "";
}

bool isCollectibleEntity(char entitySymbol) {
    int i = findEntityIndex(entitySymbol);
    return i >= 0 && ENTITY_COLLECTIBLE[i];
}

// ---------------------------------------------------------------------------
// Chote helper functions (naam, label, score, parsing)
// ---------------------------------------------------------------------------

// Floor aur room number se room ka naam wapas karna
const char* getRoomName(int floor, int room) {
    if (!isValidRoom(floor, room)) return "Unknown";
    return ROOM_NAMES[floor - 1][room - 1];
}

// Objective ka naam wapas karna
const char* getObjectiveLabel(int index) {
    if (index < 0 || index >= NUM_OBJECTIVES) return "Unknown";
    return OBJECTIVE_LABELS[index];
}

// Objective complete hone par kitne points milte hain
int getObjectiveScore(int index) {
    if (index < 0 || index >= NUM_OBJECTIVES) return 0;
    return OBJECTIVE_SCORES[index];
}

// Player ke likhe hue word se item ka symbol dhoondna ('\0' matlab nahi mila)
char findItemSymbol(const char* name) {
    if (name == nullptr || name[0] == '\0') return '\0';

    char word[MAX_NAME_LEN];
    copyString(word, name, MAX_NAME_LEN);
    trimWhitespace(word);
    toLowerCase(word);
    if (word[0] == '\0') return '\0';

    int wordLen = (int)std::strlen(word);

    for (int i = 0; i < ENTITY_TABLE_SIZE; i++) {
        const char* aliases = ENTITY_ALIASES[i];
        int pos = 0;

        // Aliases space se alag hain, har ek ko word se match karna
        while (aliases[pos] != '\0') {
            while (aliases[pos] == ' ') pos++;
            int start = pos;
            while (aliases[pos] != '\0' && aliases[pos] != ' ') pos++;
            int len = pos - start;

            if (len > 0 && len == wordLen && std::strncmp(aliases + start, word, len) == 0) {
                return ENTITY_SYMBOLS[i];
            }
        }
    }

    return '\0';
}

// "F4-R2" jaisa label parse karna (capital ya small, dash optional)
bool parseRoomLabel(const char* text, int& floor, int& room) {
    if (text == nullptr) return false;

    int pos = 0;
    if (text[pos] != 'F' && text[pos] != 'f') return false;
    pos++;

    if (!std::isdigit((unsigned char)text[pos])) return false;
    int f = 0;
    while (std::isdigit((unsigned char)text[pos])) {
        f = f * 10 + (text[pos] - '0');
        if (f > 1000) return false;
        pos++;
    }

    if (text[pos] == '-') pos++;
    if (text[pos] != 'R' && text[pos] != 'r') return false;
    pos++;

    if (!std::isdigit((unsigned char)text[pos])) return false;
    int r = 0;
    while (std::isdigit((unsigned char)text[pos])) {
        r = r * 10 + (text[pos] - '0');
        if (r > 1000) return false;
        pos++;
    }

    if (text[pos] != '\0') return false;

    floor = f;
    room = r;
    return true;
}

// ---------------------------------------------------------------------------
// File se load / save karne wale functions
//
// building.txt  : ASCII map (parsed column by column, see loadBuildingMap below)
// initial-state.txt : KEY: VALUE lines (see loadInitialState below)
// savegame.txt  : KEY: VALUE lines written by saveGameStateToFile:
//   floor, room, energy, time, score, emergency_trips
//   inventory: <symbols...>             ("none" means empty)
//   objective_<index>: yes/no
//   room_<floor>_<room>: <symbols...>   (items still lying in each room)
// ---------------------------------------------------------------------------

// line mein se agla word nikalna (space/tab se alag); false agar line khatam
static bool nextToken(const char* line, int& pos, char* token, int tokenSize) {
    while (line[pos] == ' ' || line[pos] == '\t') pos++;
    if (line[pos] == '\0') return false;

    int n = 0;
    while (line[pos] != '\0' && line[pos] != ' ' && line[pos] != '\t') {
        if (n < tokenSize - 1) token[n++] = line[pos];
        pos++;
    }
    token[n] = '\0';
    return true;
}

// '\r' / '\n' hata deta hai (CRLF files) - leading spaces ko nahi chhedta
static void stripLineEnd(char* text) {
    int n = (int)std::strlen(text);
    while (n > 0 && (text[n - 1] == '\r' || text[n - 1] == '\n')) text[--n] = '\0';
}

// symbols ki list (e.g. "K E F") ko array mein daalna
static bool parseSymbolList(const char* text, char* out, int& count, int capacity) {
    count = 0;
    int pos = 0;
    char token[MAX_NAME_LEN];

    while (nextToken(text, pos, token, MAX_NAME_LEN)) {
        char lowered[MAX_NAME_LEN];
        copyString(lowered, token, MAX_NAME_LEN);
        toLowerCase(lowered);
        if (stringEquals(lowered, "-") || stringEquals(lowered, "none")) continue;
        if (token[1] != '\0') return false;                 // sirf ek character wale symbols
        if (findEntityIndex(token[0]) < 0) return false;    // unknown entity
        if (count >= capacity) return false;
        out[count++] = token[0];
    }
    return true;
}

// ---------------------------------------------------------------------------
// ASCII map parser
//
// Each floor in building.txt is drawn on two lines:
//     F5-R1     D F5-R2     D F5-R3     W F5-R4     |      <- label line
//      7  ^     |           |     @     |   &       |      <- object line
// The label line holds four labels F#-R1..R4 and, between two labels, the
// connector symbol (D, W, L, # or L1). The object line sits directly below it.
// Room k owns the columns from its label up to (but not including) its right
// connector column, so legend text and the lift shaft on the right are never read.
// ---------------------------------------------------------------------------

static const int LABEL_LEN = 5;   // length of "F5-R1"

// Label line? Finds the 4 labels F#-R1..R4 of ONE floor. Legend lines that
// mention only two labels (e.g. "S1 = ... F1-R1 and F2-R1") are rejected.
static bool findFloorLabels(const char* line, int& floor, int starts[ROOMS_PER_FLOOR]) {
    int found = 0;
    int labelFloor = 0;
    int len = (int)std::strlen(line);

    for (int i = 0; i + LABEL_LEN <= len; i++) {
        bool isLabel = (line[i] == 'F' && std::isdigit((unsigned char)line[i + 1]) &&
                        line[i + 2] == '-' && line[i + 3] == 'R' &&
                        std::isdigit((unsigned char)line[i + 4]));
        if (!isLabel) continue;

        int f = line[i + 1] - '0';
        int r = line[i + 4] - '0';
        if (found >= ROOMS_PER_FLOOR) return false;        // more than 4 labels
        if (r != found + 1) return false;                  // must be R1,R2,R3,R4 in order
        if (found == 0) labelFloor = f;
        else if (f != labelFloor) return false;            // all labels from the same floor

        starts[found++] = i;
        i += LABEL_LEN - 1;
    }

    if (found != ROOMS_PER_FLOOR) return false;
    if (labelFloor < 1 || labelFloor > NUM_FLOORS) return false;
    floor = labelFloor;
    return true;
}

// Reads the connector symbol between label k and label k+1 and remembers its column.
static bool readConnector(const char* line, int from, int to, char& symbol, int& column) {
    char token[4];
    int n = 0;
    column = -1;

    for (int i = from; i < to && line[i] != '\0'; i++) {
        if (line[i] == ' ') continue;
        if (column < 0) column = i;
        if (n >= 3) return false;
        token[n++] = line[i];
    }
    token[n] = '\0';
    if (n == 0) return false;

    if (stringEquals(token, "D"))       symbol = CONN_DOOR;
    else if (stringEquals(token, "W"))  symbol = CONN_WINDOW;
    else if (stringEquals(token, "L"))  symbol = CONN_LOCKED_DOOR;
    else if (stringEquals(token, "#"))  symbol = CONN_SOLID_WALL;
    else if (stringEquals(token, "L1")) symbol = CONN_LIFT1;
    else return false;
    return true;
}

// Reads one object line: copies the entity symbols of room k into the room list.
static bool readObjectLine(const char* line, const int starts[ROOMS_PER_FLOOR], int roomWidth,
                           char* floorEntities /* [ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM] */,
                           int* floorCounts /* [ROOMS_PER_FLOOR] */) {
    int len = (int)std::strlen(line);

    for (int k = 0; k < ROOMS_PER_FLOOR; k++) {
        char* list = floorEntities + k * MAX_ENTITIES_PER_ROOM;   // pointer to this room's list
        int count = 0;

        for (int col = starts[k]; col < starts[k] + roomWidth && col < len; col++) {
            char c = line[col];
            if (c == ' ' || c == '|' || c == '\t') continue;
            if (findEntityIndex(c) < 0) return false;             // unknown symbol on the map

            // One ')' on the map stands for both Energy Packs of the building
            int copies = (c == ENT_ENERGY_PACK) ? ENERGY_PACKS_IN_BUILDING : 1;
            for (int i = 0; i < copies; i++) {
                if (count >= MAX_ENTITIES_PER_ROOM) return false;
                list[count++] = c;
            }
        }
        floorCounts[k] = count;
    }
    return true;
}

// Every required symbol must exist somewhere on the map.
static bool allEntitiesPresent(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                               const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    int* seen = new (std::nothrow) int[ENTITY_TABLE_SIZE];
    if (seen == nullptr) return false;
    for (int i = 0; i < ENTITY_TABLE_SIZE; i++) seen[i] = 0;

    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            for (int e = 0; e < entityCounts[f][r]; e++) {
                int idx = findEntityIndex(roomEntities[f][r][e]);
                if (idx >= 0) seen[idx]++;
            }

    bool ok = true;
    for (int i = 0; i < ENTITY_TABLE_SIZE; i++) {
        if (seen[i] == 0) ok = false;
    }
    delete[] seen;
    return ok;
}

bool loadBuildingMap(const char* path,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    if (path == nullptr) return false;
    std::ifstream file(path);
    if (!file.is_open()) return false;

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++) horizontalConn[f][c] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = ENT_NONE;
        }
    }

    // Two line buffers on the heap (freed on every exit path below)
    char* labelLine = new (std::nothrow) char[MAX_LINE_LEN];
    char* objectLine = new (std::nothrow) char[MAX_LINE_LEN];
    if (labelLine == nullptr || objectLine == nullptr) {
        delete[] labelLine;
        delete[] objectLine;
        return false;
    }

    bool floorSeen[NUM_FLOORS] = {false};
    int floorsFound = 0;
    bool ok = true;

    while (ok && file.getline(labelLine, MAX_LINE_LEN)) {
        stripLineEnd(labelLine);

        int floor = 0;
        int starts[ROOMS_PER_FLOOR] = {0, 0, 0, 0};
        if (!findFloorLabels(labelLine, floor, starts)) continue;       // not a label line
        if (floorSeen[floor - 1]) { ok = false; break; }                // floor drawn twice

        // The object line is the very next line
        if (!file.getline(objectLine, MAX_LINE_LEN)) { ok = false; break; }
        stripLineEnd(objectLine);

        // Connectors between neighbouring labels
        int connCols[ROOMS_PER_FLOOR - 1];
        for (int k = 0; k < ROOMS_PER_FLOOR - 1 && ok; k++) {
            ok = readConnector(labelLine, starts[k] + LABEL_LEN, starts[k + 1],
                               horizontalConn[floor - 1][k], connCols[k]);
        }
        if (!ok) break;

        // Width of one room = distance from its label to its right connector
        int roomWidth = connCols[0] - starts[0];
        if (roomWidth < LABEL_LEN) { ok = false; break; }

        ok = readObjectLine(objectLine, starts, roomWidth,
                            &roomEntities[floor - 1][0][0], &entityCounts[floor - 1][0]);
        if (!ok) break;

        floorSeen[floor - 1] = true;
        floorsFound++;
    }

    delete[] labelLine;
    delete[] objectLine;

    if (!ok || floorsFound != NUM_FLOORS) return false;
    return allEntitiesPresent(roomEntities, entityCounts);
}

// State file ko pehle temporary variables mein parse karte hain,
// taake load fail hone par current game kharab na ho.
struct ParsedState {
    int floor, room, energy, time, score, trips;
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount;
    bool objectives[NUM_OBJECTIVES];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR];
    bool hasRooms;
};

static bool readStateFile(const char* path, ParsedState& st) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    char line[MAX_LINE_LEN];
    char key[MAX_NAME_LEN];
    char value[MAX_LINE_LEN];

    while (file.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        if (!splitKeyValue(line, key, MAX_NAME_LEN, value, MAX_LINE_LEN)) return false;
        toLowerCase(key);

        int n = 0;
        if (stringEquals(key, "floor"))                 { if (!parseIntStrict(value, st.floor)) return false; }
        else if (stringEquals(key, "room"))             { if (!parseIntStrict(value, st.room)) return false; }
        else if (stringEquals(key, "energy"))           { if (!parseIntStrict(value, st.energy)) return false; }
        else if (stringEquals(key, "time"))             { if (!parseIntStrict(value, st.time)) return false; }
        else if (stringEquals(key, "score"))            { if (!parseIntStrict(value, st.score)) return false; }
        else if (stringEquals(key, "emergency_trips"))  { if (!parseIntStrict(value, st.trips)) return false; }
        else if (stringEquals(key, "inventory")) {
            if (!parseSymbolList(value, st.inventory, st.inventoryCount, MAX_INVENTORY_CAPACITY)) return false;
        }
        else if (std::strncmp(key, "objective_", 10) == 0) {
            int idx = 0;
            bool flag = false;
            if (!parseIntStrict(key + 10, idx) || idx < 0 || idx >= NUM_OBJECTIVES) return false;
            if (!parseYesNo(value, flag)) return false;
            st.objectives[idx] = flag;
        }
        else if (std::strncmp(key, "room_", 5) == 0) {
            int f = 0, r = 0;
            const char* us = std::strchr(key + 5, '_');
            if (us == nullptr) return false;
            char fText[MAX_NAME_LEN];
            int fLen = (int)(us - (key + 5));
            if (fLen <= 0 || fLen >= MAX_NAME_LEN) return false;
            std::memcpy(fText, key + 5, fLen);
            fText[fLen] = '\0';
            if (!parseIntStrict(fText, f) || !parseIntStrict(us + 1, r)) return false;
            if (!isValidRoom(f, r)) return false;
            if (!parseSymbolList(value, st.roomEntities[f - 1][r - 1], n, MAX_ENTITIES_PER_ROOM)) return false;
            for (int e = n; e < MAX_ENTITIES_PER_ROOM; e++) st.roomEntities[f - 1][r - 1][e] = ENT_NONE;
            st.entityCounts[f - 1][r - 1] = n;
            st.hasRooms = true;
        }
        else return false;
    }

    // Values ka sahi hona check karna
    if (!isValidRoom(st.floor, st.room)) return false;
    if (st.energy < 0 || st.energy > MAX_ENERGY) return false;
    if (st.time < 0 || st.time > MAX_TIME) return false;
    if (st.score < 0 || st.trips < 0) return false;
    return true;
}

static void initParsedState(ParsedState& st, int floor, int room, int energy, int time, int score,
                            const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                            const bool objectives[NUM_OBJECTIVES], int trips,
                            char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    st.floor = floor; st.room = room; st.energy = energy; st.time = time; st.score = score; st.trips = trips;
    st.inventoryCount = inventoryCount;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) st.inventory[i] = (i < inventoryCount) ? inventory[i] : '\0';
    for (int i = 0; i < NUM_OBJECTIVES; i++) st.objectives[i] = objectives[i];
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            st.entityCounts[f][r] = (entityCounts != nullptr) ? entityCounts[f][r] : 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
                st.roomEntities[f][r][e] = (roomEntities != nullptr) ? roomEntities[f][r][e] : ENT_NONE;
        }
    st.hasRooms = false;
}

// initial-state.txt uses KEY: VALUE lines (see data/initial-state.txt). Unknown keys are ignored
// so a longer file still loads; every value that is read is validated.
bool loadInitialState(const char* path, int& playerFloor, int& playerRoom, int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    if (path == nullptr) return false;
    std::ifstream file(path);
    if (!file.is_open()) return false;

    // Work on local copies so a bad file never leaves half-loaded values behind
    int f = 0, r = 0, e = INITIAL_ENERGY, t = INITIAL_TIME, sc = INITIAL_SCORE;
    bool flags[NUM_OBJECTIVES] = {false};
    int invCount = 0;
    char inv[MAX_INVENTORY_CAPACITY] = {0};
    bool haveEnergy = false, haveTime = false, haveScore = false;

    char* line = new (std::nothrow) char[MAX_LINE_LEN];
    if (line == nullptr) return false;
    char key[MAX_NAME_LEN];
    char value[MAX_LINE_LEN];
    bool ok = true;

    while (ok && file.getline(line, MAX_LINE_LEN)) {
        trimWhitespace(line);
        if (line[0] == '\0' || line[0] == '#') continue;
        if (!splitKeyValue(line, key, MAX_NAME_LEN, value, MAX_LINE_LEN)) { ok = false; break; }
        toLowerCase(key);

        bool flag = false;
        if (stringEquals(key, "start_room")) {
            char v[MAX_NAME_LEN];
            copyString(v, value, MAX_NAME_LEN);
            toLowerCase(v);
            if (stringEquals(v, "player_selects") || stringEquals(v, "player selects")) { f = 0; r = 0; }
            else { copyString(v, value, MAX_NAME_LEN); ok = parseRoomLabel(v, f, r) && isValidRoom(f, r); }
        }
        else if (stringEquals(key, "initial_energy")) { ok = parseIntStrict(value, e);  haveEnergy = true; }
        else if (stringEquals(key, "initial_time"))   { ok = parseIntStrict(value, t);  haveTime = true; }
        else if (stringEquals(key, "initial_score"))  { ok = parseIntStrict(value, sc); haveScore = true; }
        else if (stringEquals(key, "initial_inventory")) {
            ok = parseSymbolList(value, inv, invCount, MAX_INVENTORY_CAPACITY);
        }
        else if (stringEquals(key, "clues_collected")) {
            // NONE, or digits such as "4 2 7"
            char v[MAX_NAME_LEN];
            copyString(v, value, MAX_NAME_LEN);
            toLowerCase(v);
            if (!stringEquals(v, "none")) {
                for (int i = 0; value[i] != '\0'; i++) {
                    if (value[i] == '4') flags[OBJ_CLUE_4] = true;
                    else if (value[i] == '2') flags[OBJ_CLUE_2] = true;
                    else if (value[i] == '7') flags[OBJ_CLUE_7] = true;
                    else if (value[i] != ' ' && value[i] != ',') ok = false;
                }
            }
        }
        else if (stringEquals(key, "passenger_rescued"))     { ok = parseYesNo(value, flag); flags[OBJ_PASSENGER_RESCUED] = flag; }
        else if (stringEquals(key, "cat_rescued"))           { ok = parseYesNo(value, flag); flags[OBJ_CAT_SECURED] = flag; }
        else if (stringEquals(key, "cabinet_unlocked"))      { ok = parseYesNo(value, flag); flags[OBJ_CABINET_UNLOCKED] = flag; }
        else if (stringEquals(key, "train_key_collected"))   { ok = parseYesNo(value, flag); flags[OBJ_TRAIN_KEY] = flag; }
        else if (stringEquals(key, "fuse_installed"))        { ok = parseYesNo(value, flag); flags[OBJ_FUSE_INSTALLED] = flag; }
        else if (stringEquals(key, "lift_pass_collected"))   { ok = parseYesNo(value, flag); flags[OBJ_LIFT_PASS] = flag; }
        else if (stringEquals(key, "train_prepared"))        { ok = parseYesNo(value, flag); flags[OBJ_TRAIN_PREPARED] = flag; }
        // GAME_STATUS, MAX_ENERGY, MAX_TIME, PLAYER_AT_TRAIN: the limits live in config.h, the rest is not needed
    }
    delete[] line;

    if (!ok || !haveEnergy || !haveTime || !haveScore) return false;
    if (e < 0 || e > MAX_ENERGY || t < 0 || t > MAX_TIME || sc < 0) return false;
    updateLiftStatus(flags);

    playerFloor = f; playerRoom = r;
    energy = e; time = t; score = sc;
    inventoryCount = invCount;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = inv[i];
    for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = flags[i];
    emergencyTripsLeft = 0;
    return true;
}

bool loadGameStateFromFile(const char* path, int& playerFloor, int& playerRoom, int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    ParsedState* st = new (std::nothrow) ParsedState;
    if (st == nullptr) return false;

    initParsedState(*st, playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                    objectives, emergencyTripsLeft, roomEntities, entityCounts);

    bool ok = readStateFile(path, *st);
    if (ok) {
        playerFloor = st->floor; playerRoom = st->room; energy = st->energy; time = st->time;
        score = st->score; emergencyTripsLeft = st->trips; inventoryCount = st->inventoryCount;
        for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++) inventory[i] = st->inventory[i];
        for (int i = 0; i < NUM_OBJECTIVES; i++) objectives[i] = st->objectives[i];
        for (int f = 0; f < NUM_FLOORS; f++)
            for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
                entityCounts[f][r] = st->entityCounts[f][r];
                for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++) roomEntities[f][r][e] = st->roomEntities[f][r][e];
            }
    }
    delete st;
    return ok;
}

bool saveGameStateToFile(const char* path, int playerFloor, int playerRoom, int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    std::ofstream file(path);
    if (!file.is_open()) return false;

    file << "floor: " << playerFloor << "\n";
    file << "room: " << playerRoom << "\n";
    file << "energy: " << energy << "\n";
    file << "time: " << time << "\n";
    file << "score: " << score << "\n";
    file << "emergency_trips: " << emergencyTripsLeft << "\n";

    file << "inventory:";
    if (inventoryCount <= 0) file << " none";
    for (int i = 0; i < inventoryCount; i++) file << ' ' << inventory[i];
    file << "\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++) {
        file << "objective_" << i << ": " << (objectives[i] ? "yes" : "no") << "\n";
    }

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            file << "room_" << (f + 1) << "_" << (r + 1) << ":";
            if (entityCounts[f][r] <= 0) file << " none";
            for (int e = 0; e < entityCounts[f][r]; e++) file << ' ' << roomEntities[f][r][e];
            file << "\n";
        }
    }

    file.flush();
    return file.good();
}
