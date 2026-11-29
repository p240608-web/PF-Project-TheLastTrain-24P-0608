#include "switches.h"
#include "physics.h"
#include "util.h"
#include <cstring>

// Doors, lifts aur cabinet handle karne ka code

// Lift 1 sirf Floor 1 aur Floor 2 ke beech chalti hai
bool canUseLift1(int fromFloor, int toFloor) {
    bool fromOk = (fromFloor == 1 || fromFloor == 2);
    bool toOk = (toFloor == 1 || toFloor == 2);
    return fromOk && toOk && fromFloor != toFloor;
}

// Lift 2 Floor 2, 4 aur 5 par jati hai
// Agar lift repair hai to normal use hogi, warna emergency trips chahiye
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    bool fromOk = (fromFloor == 2 || fromFloor == 4 || fromFloor == 5);
    bool toOk = (toFloor == 2 || toFloor == 4 || toFloor == 5);

    // Check karna ke dono floors lift ke route mein hain
    if (!fromOk || !toOk || fromFloor == toFloor) return false;

    // Lift repair ho to use kar sakte hain, warna emergency trip honi chahiye
    return lift2Operational || emergencyTripsLeft > 0;
}

// Floor 3 ka locked door Master Key se open hota hai
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

// Control Panel mein Fuse install karna
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {
    // Agar Fuse pehle hi install hai to dobara nahi karna
    if (objectives[OBJ_FUSE_INSTALLED]) return false;

    // Check karna ke player ke paas Fuse hai ya nahi
    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) return false;

    // Fuse ko inventory se remove karke panel mein install karna
    removeItem(inventory, inventoryCount, ENT_FUSE);
    objectives[OBJ_FUSE_INSTALLED] = true;

    // Fuse install karne par score dena
    applyScoreDelta(score, SCORE_INSTALL_FUSE);

    // Lift 2 ka status dobara check karna
    updateLiftStatus(objectives);

    return true;
}

// Cabinet ka code 427 hai aur pehle teeno clues milne chahiye
bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    // Agar code nahi diya gaya to false return karna
    if (enteredCode == nullptr) return false;

    // Check karna ke teeno clues mil chuke hain
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) return false;

    // Enter kiya hua code original cabinet code se match karna
    return std::strcmp(enteredCode, CABINET_CODE) == 0;
}