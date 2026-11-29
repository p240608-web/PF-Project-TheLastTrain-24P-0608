#include "physics.h"
#include "util.h"

// Movement aur energy/time waghera handle karne ka kaam

// Check karna ke room number sahi hai ya nahi
bool isValidRoom(int floor, int room) {
    return floor >= 1 && floor <= NUM_FLOORS && room >= 1 && room <= ROOMS_PER_FLOOR;
}

// Check karna ke ek room se doosre room tak direct rasta hai ya nahi
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {
    outConnType = CONN_NONE;

    // Agar room valid nahi ya dono rooms same hain to aage nahi jana
    if (!isValidRoom(fromF, fromR) || !isValidRoom(toF, toR)) return false;
    if (fromF == toF && fromR == toR) return false;

    // Agar dono rooms same floor par hain
    if (fromF == toF) {
        int difference = (fromR > toR) ? (fromR - toR) : (toR - fromR);

        // Rooms ek doosre ke bilkul sath hone chahiye
        if (difference != 1) return false;

        int lowerRoom = (fromR < toR) ? fromR : toR;
        char link = horizontalConn[fromF - 1][lowerRoom - 1];

        // In raste se player move kar sakta hai
        if (link == CONN_DOOR || link == CONN_WINDOW || link == CONN_LOCKED_DOOR) {
            outConnType = link;
            return true;
        }

        // Yahan wall ya lift ka shaft hai, is liye direct walk nahi ho sakti
        if (link == CONN_SOLID_WALL || link == CONN_LIFT1) outConnType = link;
        return false;
    }

    int lowFloor = (fromF < toF) ? fromF : toF;
    int highFloor = (fromF < toF) ? toF : fromF;

    // Dekh rahe hain ke stairs ka connection available hai ya nahi
    if (fromR == 1 && toR == 1) {
        if ((lowFloor == 1 && highFloor == 2) ||
            (lowFloor == 2 && highFloor == 3) ||
            (lowFloor == 4 && highFloor == 5)) {
            outConnType = CONN_STAIRS;
            return true;
        }
    }

    // Lift 1 ka connection check kar rahe hain
    if (lowFloor == 1 && highFloor == 2 &&
        (fromR == 2 || fromR == 3) && (toR == 2 || toR == 3)) {
        outConnType = CONN_LIFT1;
        return true;
    }

    // Lift 2 ka connection check kar rahe hain
    if (fromR == 4 && toR == 4 &&
        (fromF == 2 || fromF == 4 || fromF == 5) &&
        (toF == 2 || toF == 4 || toF == 5)) {
        outConnType = CONN_LIFT2;
        return true;
    }

    return false;
}

// Check karna ke player is raste se ja sakta hai ya nahi
bool canTraverse(int targetFloor, int targetRoom, char connType,
                 const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                 int emergencyTripsLeft, bool lift2Operational) {
    (void)targetFloor;
    (void)targetRoom;

    // Raste ki type ke hisaab se check karenge
    switch (connType) {
        case CONN_DOOR:
        case CONN_WINDOW:
        case CONN_STAIRS:
        case CONN_LIFT1:
            return true;

        case CONN_LOCKED_DOOR:
            // Locked door ke liye master key honi chahiye
            return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);

        case CONN_LIFT2:
            // Agar lift chal rahi hai to seedha use kar sakte hain
            if (lift2Operational) return true;

            // Warna emergency card aur trip dono available hone chahiye
            return hasItem(inventory, inventoryCount, ENT_EMERGENCY_CARD) &&
                   emergencyTripsLeft > 0;

        default:
            return false;
    }
}

// Move karne se kitni energy aur time kam hoga
bool getMoveCost(char connType, int& energyDelta, int& timeDelta) {
    switch (connType) {
        case CONN_DOOR:
        case CONN_LOCKED_DOOR:
        case CONN_STAIRS:
            energyDelta = COST_MOVE_ORDINARY_ENERGY;
            timeDelta = COST_MOVE_ORDINARY_TIME;
            return true;

        case CONN_WINDOW:
            energyDelta = COST_MOVE_WINDOW_ENERGY;
            timeDelta = COST_MOVE_WINDOW_TIME;
            return true;

        case CONN_LIFT1:
        case CONN_LIFT2:
            energyDelta = COST_MOVE_LIFT_ENERGY;
            timeDelta = COST_MOVE_LIFT_TIME;
            return true;

        default:
            return false;
    }
}

// Player ki energy aur time ko update karna
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {
    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

// Score mein points add ya minus karna
void applyScoreDelta(int& score, int deltaScore) {
    score += deltaScore;

    // Score zero se neeche nahi jana chahiye
    if (score < 0) score = 0;
}

// Check karna ke inventory mein ye item mojood hai ya nahi
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) return true;
    }

    return false;
}

// Inventory mein naya item add karna
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    // Agar inventory full hai ya count ghalat hai to item add nahi hoga
    if (inventoryCount < 0 || inventoryCount >= MAX_INVENTORY_CAPACITY) return false;

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;
    return true;
}

// Inventory se item nikalna
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++) {
        if (inventory[i] == itemSymbol) {

            // Item remove karne ke baad baqi items ko ek step peeche kar do
            for (int j = i; j < inventoryCount - 1; j++) {
                inventory[j] = inventory[j + 1];
            }

            inventoryCount--;
            return true;
        }
    }

    return false;
}

// Room ki list mein kisi item ko dhoondna
int findEntityInList(const char* list, int count, char symbol) {
    // Agar list empty ya null hai to item nahi mila
    if (list == nullptr) return -1;

    for (int i = 0; i < count; i++) {
        if (list[i] == symbol) return i;
    }

    return -1;
}

// Room ki list se kisi item ko remove karna
bool removeEntityFromList(char* list, int& count, char symbol) {
    int index = findEntityInList(list, count, symbol);

    // Agar item nahi mila to false return kar do
    if (index < 0) return false;

    // Baqi items ko peeche shift kar rahe hain
    for (int j = index; j < count - 1; j++) {
        list[j] = list[j + 1];
    }

    list[count - 1] = ENT_NONE;
    count--;
    return true;
}

// Lift 2 chal rahi hai ya nahi, uska status update karna
void updateLiftStatus(bool objectives[NUM_OBJECTIVES]) {
    // Lift tabhi active hogi jab fuse install ho aur lift pass bhi mil gaya ho
    objectives[OBJ_LIFT2_ACTIVE] = objectives[OBJ_FUSE_INSTALLED] && objectives[OBJ_LIFT_PASS];
}

// Check karna ke koi room start ke liye sahi hai (valid ho aur bahar jane ka rasta bhi ho)
bool validateStartingRoom(int floor, int room,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (!isValidRoom(floor, room)) return false;

    // Saare rooms mein se koi ek bhi direct connected hai to room theek hai
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char link;
            if (isDirectlyConnected(floor, room, f, r, horizontalConn, link)) return true;
        }
    }

    return false;
}

// Start room se kitne rooms tak pohancha ja sakta hai (start room bhi count hota hai).
// Yahan sirf raste dekhe jate hain, locked door ya lift ki shartein nahi.
int countReachableRooms(int floor, int room,
                        const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (!isValidRoom(floor, room)) return 0;

    const int total = NUM_FLOORS * ROOMS_PER_FLOOR;
    bool visited[NUM_FLOORS * ROOMS_PER_FLOOR] = {false};
    int queue[NUM_FLOORS * ROOMS_PER_FLOOR];
    int head = 0;
    int tail = 0;
    int count = 0;

    // Rooms ko ek number dete hain: (floor - 1) * ROOMS_PER_FLOOR + (room - 1)
    int startId = (floor - 1) * ROOMS_PER_FLOOR + (room - 1);
    visited[startId] = true;
    queue[tail++] = startId;
    count = 1;

    // Breadth-first search se connected rooms ginna
    while (head < tail) {
        int id = queue[head++];
        int curF = id / ROOMS_PER_FLOOR + 1;
        int curR = id % ROOMS_PER_FLOOR + 1;

        for (int f = 1; f <= NUM_FLOORS; f++) {
            for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
                int nextId = (f - 1) * ROOMS_PER_FLOOR + (r - 1);
                if (nextId >= total || visited[nextId]) continue;

                char link;
                if (isDirectlyConnected(curF, curR, f, r, horizontalConn, link)) {
                    visited[nextId] = true;
                    queue[tail++] = nextId;
                    count++;
                }
            }
        }
    }

    return count;
}
