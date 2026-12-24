#ifndef GROUPNODE_H
#define GROUPNODE_H

#include <string>

class Person; // forward declaration (Person.h)

// A node of a Contact Network tree. A node is either a GROUP (person == nullptr)
// or a PERSON LEAF (person != nullptr).
//
// The children of a node are stored as a SORTED SINGLY LINKED LIST:
//   firstChild  -> head of this node's children list
//   nextSibling -> next node in the PARENT's children list
// Group children are sorted by name (std::string order), person children are sorted by person id.
// You may NOT store children in a vector or any other container.
//
// THIS STRUCT IS GIVEN COMPLETE. Do not change existing members; you may add new ones.
struct GroupNode
{
    std::string name;    // local name, e.g. "F3" (for a person leaf it is the person's name)
    std::string groupId; // full id, e.g. "R:Ankara/Cankaya/B12/F3" (for a person leaf: "#<id>")
    char tree;           // 'R', 'W' or 'S'
    int depth;           // root = 0

    GroupNode *parent;
    GroupNode *firstChild;
    GroupNode *nextSibling;

    Person *person;      // non-null only for person leaves

    bool quarantined = false;
    bool manual = false;   // manual quarantine (QUARANTINE GROUP) is never lifted automatically
    int zeroStreak = 0;    // days in a row with inf == 0 while quarantined (spec 3.2, step 5)

    int count = 0;       // people in this subtree
    int inf = 0;         // INFECTED people in this subtree, at any restriction level
    int freeInf = 0;     // INFECTED people in this subtree who are free
    int quarInf = 0;     // home level only: INFECTED people living here who are at home (quarantined)

    GroupNode(const std::string &name, const std::string &groupId, char tree, int depth,
              GroupNode *parent, Person *person = nullptr)
        : name(name), groupId(groupId), tree(tree), depth(depth), parent(parent),
          firstChild(nullptr), nextSibling(nullptr), person(person) {}

    bool isPerson() const { return person != nullptr; }

    // Nodes are freed by ContactTree's destructor, not here.
    ~GroupNode() {}
};

#endif
