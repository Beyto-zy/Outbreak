#ifndef OUTBREAK_H
#define OUTBREAK_H

#include <string>
#include <vector>
#include <iostream>
#include "Person.h"
#include "GroupNode.h"
#include "ContactTree.h"
#include "TriageAVL.h"

struct Parameters
{
    int infectThreshold = 0; // INFECT_THRESHOLD
    int recoveryDays = 0;    // RECOVERY_DAYS
    int liftDays = 0;        // LIFT_DAYS
};

// Result of movePerson (MOVE ID command)
struct MoveResult
{
    enum Outcome
    {
        MOVED,        // the person was moved
        CANNOT_LEAVE, // refused: the person's current group (or an ancestor) is quarantined
        CANNOT_ENTER  // refused: the target group (or an ancestor) is quarantined
    };
    Outcome outcome;
    GroupNode *blockingGroup; // the nearest quarantined group if refused, nullptr if moved
};

class Outbreak
{
private:
    ContactTree residence; // 'R'
    ContactTree work;      // 'W'
    ContactTree school;    // 'S'
    TriageAVL triage;
    std::vector<Person *> people; // people[id]
    Parameters params;
    int day;

    // Given: split a line by whitespace
    static std::vector<std::string> parseInputLine(const std::string &line);

public:
    Outbreak();
    ~Outbreak();

    Outbreak(const Outbreak &) = delete;
    Outbreak &operator=(const Outbreak &) = delete;

    // ---- Getters / setters (given) ----
    ContactTree &getTree(int index); // 0 = R, 1 = W, 2 = S
    ContactTree &getTree(char letter);
    TriageAVL &getTriage();
    Person *getPerson(int id);
    int getNumPeople() const;
    int getDay() const;
    Parameters &getParameters();
    Person *addPerson(const std::string &name);       // creates a person with the next id
    GroupNode *findGroup(const std::string &groupId); // looks in the tree named by the id's letter

    // ---- Loading (given) ----
    void loadConfig(const std::string &filename);
    void loadNetwork(const std::string &filename);
    void loadPeople(const std::string &filename);

    // ---- State changes ----
    // Set status / isolation / quarantineCount of person and update the counters in all three trees
    void changeState(Person *person, Status status, bool isolated, int quarantineCount);
    void quarantineGroup(GroupNode *group, bool manual); // spec 1.5
    void liftQuarantine(GroupNode *group);               // spec 1.5

    // ---- Commands (spec 3.1); none of them prints or refreshes the Triage Tree ----
    bool infect(Person *person);                           // INFECT ID: true if the person was infected
    bool isolate(Person *person);                          // ISOLATE ID: true if the person was isolated
    bool release(Person *person);                          // RELEASE ID: true if the person was released
    std::vector<Person *> isolateTop(int k);               // ISOLATE_TOP: the people isolated, in triage order
    MoveResult movePerson(Person *person, GroupNode *group); // MOVE ID

    // ---- Risk ----
    int exposure(int personId, int treeIndex) const;
    int risk(int personId) const; // sum of exposures over the three trees
    long totalRisk() const;       // sum of risks of all eligible people

    // ---- Simulation ----
    void refreshTriage();                          // spec 2.4
    std::vector<GroupNode *> autoQuarantinePass(); // spec 3.2 step 4, all trees
    std::vector<GroupNode *> liftPass();           // spec 3.2 step 5, all trees
    void advanceDay(std::ostream &log);            // spec 3.2
    int impact(GroupNode *group);                  // spec 3.3; state unchanged afterwards
    void runCommand(const std::string &line, std::ostream &log);                   // spec 3.1
    void runCommandsFile(const std::string &filename, const std::string &logFile); // given

    // ---- Output ----
    void writeOutputs(const std::string &networkFile, const std::string &triageFile) const; // given
};

#endif
