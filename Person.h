#ifndef PERSON_H
#define PERSON_H

#include <string>

class GroupNode; // forward declaration (GroupNode.h)

// Number of trees in the Contact Network and their letters, in this fixed order
const int NUM_TREES = 3;
const char TREE_LETTERS[NUM_TREES] = {'R', 'W', 'S'}; // Residence, Work, School

// Returns 0 for 'R', 1 for 'W', 2 for 'S', -1 otherwise
inline int treeIndex(char letter)
{
    for (int i = 0; i < NUM_TREES; i++)
        if (TREE_LETTERS[i] == letter)
            return i;
    return -1;
}

enum Status
{
    SUSCEPTIBLE,
    INFECTED,
    RECOVERED
};

inline std::string statusToString(Status s)
{
    switch (s)
    {
    case SUSCEPTIBLE: return "SUSCEPTIBLE";
    case INFECTED:    return "INFECTED";
    default:          return "RECOVERED";
    }
}

// THIS CLASS IS GIVEN COMPLETE. Do not change existing members; you may add new ones.
class Person
{
public:
    const int id;            // 0 .. N-1
    const std::string name;  // unique, no spaces

    Status status = SUSCEPTIBLE;
    bool isolated = false;   // ISOLATE ID / RELEASE ID
    int quarantineCount = 0; // number of quarantined groups this person is in
    int infectionDay = -1;   // day on which the person became INFECTED

    // Leaf node of this person in each tree (index with treeIndex()), nullptr if none
    GroupNode *leaf[NUM_TREES] = {nullptr, nullptr, nullptr};

    // Triage Tree bookkeeping: is the person in the Triage Tree, and with which risk key
    bool inTriage = false;
    int triageKey = 0;

    Person(int id, const std::string &name) : id(id), name(name) {}

    // Restriction levels (Background): isolated beats home; home = in at least one quarantined group
    bool isFree() const { return !isolated && quarantineCount == 0; }
    bool isAtHome() const { return !isolated && quarantineCount > 0; }
    // Can be infected / be at risk: SUSCEPTIBLE and not isolated (people at home ARE eligible)
    bool isEligible() const { return status == SUSCEPTIBLE && !isolated; }

    // How a person appears in log lines: just the name
    std::string tag() const { return name; }
};

#endif
