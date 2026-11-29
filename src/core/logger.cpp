#include "logger.h"
#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <new>

using namespace std;

// Audit log ka data yahan rakha hai
static AuditEntry* g_audit = nullptr;
static int g_auditCount = 0;
static int g_auditCapacity = 0;

// Summary banate waqt player ki kuch extra details chahiye hoti hain
static int g_ctxFloor = 0;
static int g_ctxRoom = 0;
static char g_ctxInventory[MAX_INVENTORY_CAPACITY];
static int g_ctxInventoryCount = 0;
static int g_ctxTrips = 0;

bool auditLogInit()
{
    const int firstBlock = 16;

    if (g_audit == nullptr)
    {
        g_audit = new (nothrow) AuditEntry[firstBlock];

        if (g_audit == nullptr)
        {
            g_auditCapacity = 0;
            g_auditCount = 0;
            return false;
        }

        g_auditCapacity = firstBlock;
    }

    // Purana record hata kar naya log start kar rahe hain
    g_auditCount = 0;
    return true;
}

void auditLogRecord(const char* commandText, bool accepted, int energy, int time, int score)
{
    if (g_audit == nullptr)
    {
        return;
    }

    // Agar array mein jagah na bache to usko bara kar do
    if (g_auditCount >= g_auditCapacity)
    {
        int newCapacity = g_auditCapacity * 2;
        AuditEntry* bigger = new (nothrow) AuditEntry[newCapacity];

        if (bigger == nullptr)
        {
            return;
        }

        for (int i = 0; i < g_auditCount; i++)
        {
            bigger[i] = g_audit[i];
        }

        delete[] g_audit;
        g_audit = bigger;
        g_auditCapacity = newCapacity;
    }

    // Ab command ki info agli khaali jagah par save kar do
    AuditEntry* entry = &g_audit[g_auditCount];

    entry->step = g_auditCount + 1;
    copyString(entry->text, commandText, MAX_NAME_LEN * 2);
    entry->accepted = accepted;
    entry->energy = energy;
    entry->time = time;
    entry->score = score;

    g_auditCount++;
}

void auditLogFree()
{
    delete[] g_audit;
    g_audit = nullptr;
    g_auditCount = 0;
    g_auditCapacity = 0;
}

int auditLogCount()
{
    return g_auditCount;
}

// Summary banane se pehle player ki extra details yahan save hoti hain
void setSummaryContext(int floor, int room, const char inventory[MAX_INVENTORY_CAPACITY],
                       int inventoryCount, int emergencyTripsLeft)
{
    g_ctxFloor = floor;
    g_ctxRoom = room;

    if (inventoryCount < 0) inventoryCount = 0;
    if (inventoryCount > MAX_INVENTORY_CAPACITY) inventoryCount = MAX_INVENTORY_CAPACITY;

    for (int i = 0; i < inventoryCount; i++)
    {
        g_ctxInventory[i] = inventory[i];
    }
    g_ctxInventoryCount = inventoryCount;
    g_ctxTrips = emergencyTripsLeft;
}

// Game khatam hone par summary report file mein likhna
void writeGameSummaryReport(const char* path, int score, int energy, int time,
                            const bool objectives[NUM_OBJECTIVES], bool victory)
{
    ofstream out(path);

    if (!out.is_open())
    {
        cerr << "Warning: could not write the summary file " << path << "\n";
        return;
    }

    out << "===========================================\n";
    out << " THE LAST TRAIN - MISSION SUMMARY\n";
    out << "===========================================\n\n";

    // Result line: victory, defeat (with the reason) or a session the player ended
    const char* resultText = "SESSION ENDED BY THE PLAYER - mission not finished.";
    if (victory) resultText = "VICTORY";
    else if (objectives[OBJ_MISSION_FAILED]) resultText = (energy <= 0) ? "DEFEAT - Energy ran out" : "DEFEAT - Time ran out";
    out << "Result            : " << resultText << "\n";
    out << "Final score       : " << score << " / " << MAX_SCORE << "\n";
    out << "Energy remaining  : " << energy << " / " << MAX_ENERGY << "\n";
    out << "Time remaining    : " << time << " / " << MAX_TIME << "\n";
    out << "Final location    : F" << g_ctxFloor << "-R" << g_ctxRoom
        << " " << getRoomName(g_ctxFloor, g_ctxRoom) << "\n";

    // Trips used = trips granted by the Emergency Access Card minus trips left (0 if no card was found)
    bool hasCard = hasItem(g_ctxInventory, g_ctxInventoryCount, ENT_EMERGENCY_CARD);
    int tripsUsed = hasCard ? (EMERGENCY_TRIPS_GRANTED - g_ctxTrips) : 0;
    if (tripsUsed < 0) tripsUsed = 0;
    out << "Emergency Lift 2 trips used : " << tripsUsed << " of " << EMERGENCY_TRIPS_GRANTED
        << " (left: " << g_ctxTrips << ")\n";

    out << "Inventory         : ";
    if (g_ctxInventoryCount <= 0)
    {
        out << "(empty)";
    }
    for (int i = 0; i < g_ctxInventoryCount; i++)
    {
        if (i > 0) out << ", ";
        out << getEntityName(g_ctxInventory[i]);
    }
    out << "\n\nObjectives\n----------\n";

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        out << "[" << (objectives[i] ? 'x' : ' ') << "] " << getObjectiveLabel(i);
        if (objectives[i] && getObjectiveScore(i) > 0)
        {
            out << "  (+" << getObjectiveScore(i) << ")";
        }
        out << "\n";
    }

    // Session audit: kitni commands chali, kitni reject hui (free), aur score ka cross-check
    int acceptedCount = 0;
    for (int i = 0; i < g_auditCount; i++)
    {
        if (g_audit[i].accepted) acceptedCount++;
    }
    int expectedScore = 0;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i]) expectedScore += getObjectiveScore(i);
    }

    out << "\nSession audit\n-------------\n";
    out << "Commands typed   : " << g_auditCount << "\n";
    out << "Accepted         : " << acceptedCount << "\n";
    out << "Rejected (free)  : " << (g_auditCount - acceptedCount) << "\n";
    out << "Score check (objectives vs score) : ";
    if (expectedScore == score) out << "OK\n";
    else out << "MISMATCH (objectives give " << expectedScore << ", score is " << score << ")\n";

    // Har command ka record table ki shakal mein
    out << "\nCommand log\n-----------\n";

    if (g_audit == nullptr || g_auditCount == 0)
    {
        out << "(no commands recorded)\n";
        return;
    }

    out << left << setw(6) << "Step" << setw(34) << "Command" << setw(10) << "Accepted"
        << right << setw(8) << "Energy" << setw(8) << "Time" << setw(8) << "Score" << "\n";

    for (int i = 0; i < g_auditCount; i++)
    {
        out << left << setw(6) << g_audit[i].step << setw(34) << g_audit[i].text
            << setw(10) << (g_audit[i].accepted ? "yes" : "no")
            << right << setw(8) << g_audit[i].energy << setw(8) << g_audit[i].time
            << setw(8) << g_audit[i].score << "\n";
    }
}
