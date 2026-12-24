#include "Outbreak.h"
#include <fstream>
#include <sstream>

Outbreak::Outbreak() : residence('R'), work('W'), school('S'), day(0) {}

Outbreak::~Outbreak()
{
    for(size_t i = 0; i < people.size(); i++){
        delete people[i];
    }
    // TODO: Free every Person (the trees and the triage tree free their own nodes)
}

// ------------------------------------------------------------------ given helpers

// Given helper: split a line by whitespace
std::vector<std::string> Outbreak::parseInputLine(const std::string &line)
{
    std::vector<std::string> tokens;
    std::stringstream stream(line);
    std::string token;
    while (stream >> token)
        tokens.push_back(token);
    return tokens;
}

// Given helper: remove everything from # on
std::string stripComment(const std::string &line)
{
    size_t position = line.find('#');
    return position == std::string::npos ? line : line.substr(0, position);
}

// Given helper: names separated by single spaces
std::string joinNames(const std::vector<Person *> &people)
{
    std::string text;
    for (size_t i = 0; i < people.size(); i++)
        text += (i ? " " : "") + people[i]->name;
    return text;
}

// Given helper: group ids separated by single spaces
std::string joinGroups(const std::vector<GroupNode *> &groups)
{
    std::string text;
    for (size_t i = 0; i < groups.size(); i++)
        text += (i ? " " : "") + groups[i]->groupId;
    return text;
}

// ------------------------------------------------------------------ state

void Outbreak::changeState(Person *person, Status status, bool isolated, int quarantineCount)
{
    if(person == nullptr) return;

    bool oldInf = (person->status == INFECTED);
    bool oldFree = (oldInf && person->isFree());
    bool oldHome = (oldInf && person->isAtHome());

    person->status = status;
    person->isolated = isolated;
    person->quarantineCount = quarantineCount;

    bool newInf = (person->status == INFECTED);
    bool newFree = (newInf && person->isFree());
    bool newHome = (newInf && person->isAtHome());

    int dInf = (newInf ? 1 : 0) - (oldInf ? 1 : 0);
    int dFree = (newFree ? 1 : 0) - (oldFree ? 1 : 0);
    int dQuar = (newHome ? 1 : 0) - (oldHome ? 1 : 0);

    if(dQuar != 0 && person->leaf[0] != nullptr && person->leaf[0]->parent != nullptr) person->leaf[0]->parent->quarInf += dQuar;

    if(dInf != 0 || dFree != 0){
        for(int i = 0; i < NUM_TREES; i++){
            GroupNode *leaf = person->leaf[i];
            if(leaf == nullptr) continue;
            for(GroupNode *curr = leaf->parent; curr != nullptr; curr = curr->parent){
                curr->inf += dInf;
                curr->freeInf += dFree;
            }
        }
    }
    // TODO: spec 1.4 - set person's status, isolation flag and quarantineCount, and update
    // inf / freeInf / quarInf in ALL THREE trees so they match the new state.
    // Hint: take the person's old share out of the counters, change the person,
    // then put the new share back in. A person who is not INFECTED has no share.
}

void Outbreak::quarantineGroup(GroupNode *group, bool manual)
{
    if(group == nullptr || group->isPerson()) return;

    if(!group->quarantined){
        group->quarantined = true;
        group->manual = manual;
        group->zeroStreak = 0;

        std::vector<Person *> mems = getTree(group->tree).members(group);
        for(size_t i = 0; i < mems.size(); i++){
            Person *p = mems[i];
            changeState(p, p->status, p->isolated, p->quarantineCount + 1);
        }
    }

    if(manual) group->manual = true;
    // TODO: spec 1.5
    // - if group is not quarantined: mark it, reset zeroStreak, quarantineCount + 1 for every member
    // - if manual: mark the quarantine as manual
}

void Outbreak::liftQuarantine(GroupNode *group)
{
    if(group == nullptr || group->isPerson() || !group->quarantined) return;

    group->quarantined = false;
    group->manual = false;
    group->zeroStreak = 0;

    std::vector<Person *> mems = getTree(group->tree).members(group);
    for(size_t i = 0; i < mems.size(); i++){
        Person *p = mems[i];
        changeState(p, p->status, p->isolated, p->quarantineCount - 1);
    }
    // TODO: spec 1.5
    // - if group is quarantined: clear the mark, quarantineCount - 1 for every member
    // - clear manual, reset zeroStreak
}

// ------------------------------------------------------------------ commands

bool Outbreak::infect(Person *person)
{
    if(person == nullptr || person->status != SUSCEPTIBLE) return false;

    person->infectionDay = day;
    changeState(person, INFECTED, person->isolated, person->quarantineCount);
    return true;
    // TODO: spec 3.1 INFECT - if the person is SUSCEPTIBLE (at any restriction level), make them INFECTED
    // with infection day = today and return true; otherwise return false.
}

bool Outbreak::isolate(Person *person)
{
    if(person == nullptr || person->status == RECOVERED || person->isolated) return false;

    changeState(person, person->status, true, person->quarantineCount);
    return true;
    // TODO: spec 3.1 ISOLATE - if the person is not RECOVERED and not isolated, isolate them
    // and return true; otherwise return false.
}

bool Outbreak::release(Person *person)
{
    if(person == nullptr || !person->isolated) return false;

    changeState(person, person->status, false, person->quarantineCount);
    return true;
    // TODO: spec 3.1 RELEASE - if the person is isolated, release them and return true;
    // otherwise return false.
}

std::vector<Person *> Outbreak::isolateTop(int k)
{
    std::vector<Person *> isolated;
    if(k <= 0) return isolated;

    std::vector<const TriageNode *> topNodes = triage.top(k);
    for(size_t i = 0; i < topNodes.size(); i++){
        Person *p = getPerson(topNodes[i]->personId);
        if(p != nullptr && isolate(p)) isolated.push_back(p);
    }

    // TODO: spec 3.1 ISOLATE_TOP - isolate the first k people of the Triage Tree (as it is
    // before this call) and return them in triage order.
    return isolated;
}

MoveResult Outbreak::movePerson(Person *person, GroupNode *group)
{
    MoveResult result;
    result.outcome = MoveResult::MOVED;
    result.blockingGroup = nullptr;

    if(person == nullptr || group == nullptr) return result;

    ContactTree &tree = getTree(group->tree);
    int idx = treeIndex(group->tree);
    GroupNode *currLeaf = person->leaf[idx];

    if(currLeaf != nullptr){
        GroupNode *blockLeave = tree.nearestQuarantined(currLeaf->parent);
        if(blockLeave != nullptr){
            result.outcome = MoveResult::CANNOT_LEAVE;
            result.blockingGroup = blockLeave;
            return result;
        }
    }

    GroupNode *blockEnter = tree.nearestQuarantined(group);
    if(blockEnter != nullptr){
        result.outcome = MoveResult::CANNOT_ENTER;
        result.blockingGroup = blockEnter;
        return result;
    }

    tree.detachPerson(person);
    tree.attachPerson(person, group);

    // TODO: spec 1.6 - move person to group (a deepest-level group of one tree).
    // Refused if the person's current group in that tree, or an ancestor, is quarantined
    //   -> CANNOT_LEAVE, blockingGroup = the nearest quarantined group;
    // otherwise refused if group, or an ancestor, is quarantined
    //   -> CANNOT_ENTER, blockingGroup = the nearest quarantined group.
    // Otherwise detach the person from that tree (if they are in it), attach them to group -> MOVED.
    return result;
}

// ------------------------------------------------------------------ risk

int Outbreak::exposure(int personId, int treeIdx) const
{
    if(personId < 0 || personId >= (int)people.size()) return 0;
    const Person *p = people[personId];
    if(!p->isEligible()) return 0;

    if(treeIdx == 0) return residence.exposure(p);
    if(treeIdx == 1) return work.exposure(p);
    if(treeIdx == 2) return school.exposure(p);
    return 0;
    // TODO: exposure of the person in the given tree
}

int Outbreak::risk(int personId) const
{
    if(personId < 0 || personId >= (int)people.size()) return 0;
    if(!people[personId]->isEligible()) return 0;
    return exposure(personId, 0) + exposure(personId, 1) + exposure(personId, 2);
    // TODO: spec 1.3 - sum of the three exposures
}

long Outbreak::totalRisk() const
{
    long total = 0;
    for(size_t i = 0; i < people.size(); i++){
        if(people[i]->isEligible()) total += risk((int)i);
    }
    return total;
    // TODO: sum of the risks of all ELIGIBLE people
}

// ------------------------------------------------------------------ simulation

void Outbreak::refreshTriage()
{
    for(size_t i = 0; i < people.size(); i++){
        Person *p = people[i];
        int currRisk = p->isEligible() ? risk(p->id) : 0;
        bool shouldBeIn = p->isEligible() && currRisk > 0;

        if(p->inTriage && (!shouldBeIn || p->triageKey != currRisk)){
            triage.remove(p->triageKey, p->id);
            p->inTriage = false;
            p->triageKey = 0;
        }

        if(shouldBeIn && !p->inTriage){
            triage.insert(currRisk, p->id, p->name);
            p->inTriage = true;
            p->triageKey = currRisk;
        }
    }
    // TODO: spec 2.4 - go through the people in increasing id order and, for each person,
    // work out where they should be:
    //   1. In the tree with their current risk as key
    //      if they are eligible and their risk is greater than 0
    //   2. If they are in the tree with a different key, or should not be in it at all,
    //      remove their old node (key: person->triageKey).
    //   3. If they should be in the tree and are not (any more), insert them with their risk.
    //   A person whose key has not changed is left alone (no remove, no insert).
    //   Keep person->inTriage and person->triageKey up to date.
    // Follow this order exactly: the shape of the AVL tree depends on it.
}

std::vector<GroupNode *> Outbreak::autoQuarantinePass()
{
    std::vector<GroupNode *> quarantined;

    for(int t = 0; t < NUM_TREES; t++){
        ContactTree &tree = getTree(t);
        std::vector<GroupNode *> groups = tree.postorderGroups();
        for(size_t i = 0; i < groups.size(); i++){
            GroupNode *g = groups[i];
            if(g->quarantined || g->depth == 0) continue;

            bool shouldQuar = false;
            if(g->depth == tree.leafDepth()){
                shouldQuar = (2 * g->inf > g->count);
            }
            else{
                shouldQuar = tree.isCascade(g);
            }

            if(shouldQuar){
                quarantineGroup(g, false);
                quarantined.push_back(g);
            }
        }
    }

    // TODO: spec 3.2 step 4 - for trees R, W, S, visit groups in post-order.
    // Skip groups that are already quarantined, and roots (never quarantined automatically).
    // Deepest-level group: quarantine if strictly more than half of its people are infected.
    // Any other group:     quarantine if strictly more than half of its child groups are quarantined.
    // Set manual = false
    // Append each one to quarantined.
    return quarantined;
}

std::vector<GroupNode *> Outbreak::liftPass()
{
    std::vector<GroupNode *> lifted;

    for(int t = 0; t < NUM_TREES; t++){
        ContactTree &tree = getTree(t);
        std::vector<GroupNode *> nodes = tree.preorder();
        for(size_t i = 0; i < nodes.size(); i++){
            GroupNode *g = nodes[i];
            if(g->isPerson()) continue;
            if(!g->quarantined || g->manual) continue;

            if(g->inf == 0 && !tree.isCascade(g)){
                g->zeroStreak++;
            }
            else{
                g->zeroStreak = 0;
            }

            if(g->zeroStreak >= params.liftDays){
                liftQuarantine(g);
                lifted.push_back(g);
            }
        }
    }

    // TODO: spec 3.2 step 5 - for trees R, W, S, visit groups in pre-order.
    // For every automatic quarantine:
    //   if inf == 0 and isCascade is false -> zeroStreak++, else zeroStreak = 0
    //   if zeroStreak >= liftDays -> lift, append to lifted
    return lifted;
}

void Outbreak::advanceDay(std::ostream &log)
{
    day++;

    std::vector<Person *> recovered;
    for(size_t i = 0; i < people.size(); i++){
        Person *p = people[i];
        if(p->status == INFECTED && (day - p->infectionDay >= params.recoveryDays)){
            changeState(p, RECOVERED, p->isolated, p->quarantineCount);
            recovered.push_back(p);
        }
    }

    std::vector<Person *> newlyInfected;
    for(size_t i = 0; i < people.size(); i++){
        Person *p = people[i];
        if(p->isEligible() && risk(p->id) >= params.infectThreshold) newlyInfected.push_back(p);
    }

    for(size_t i = 0; i < newlyInfected.size(); i++){
        Person *p = newlyInfected[i];
        p->infectionDay = day;
        changeState(p, INFECTED, p->isolated, p->quarantineCount);
    }

    std::vector<GroupNode *> quarantined = autoQuarantinePass();
    std::vector<GroupNode *> lifted = liftPass();
    refreshTriage();

    log << "Day " << day << ": recovered [" << joinNames(recovered) << "] infected [" << joinNames(newlyInfected)
        << "] quarantined [" << joinGroups(quarantined) << "] lifted [" << joinGroups(lifted) << "]" << std::endl;
    // TODO: spec 3.2, in this exact order:
    // 1. day++
    // 2. recoveries
    // 3. new infections (compute ALL risks first, then infect)
    // 4. autoQuarantinePass()
    // 5. liftPass()
    // 6. refreshTriage()
    // Use joinNames / joinGroups for the lists:
    // Use log << "Day " << day << ": recovered [" << ... << "] infected [" << ... << "] quarantined ["
    //         << ... << "] lifted [" << ... << "]" << std::endl;
}

int Outbreak::impact(GroupNode *group)
{
    if(group == nullptr || group->quarantined) return 0;

    long before = totalRisk();
    int oldStreak = group->zeroStreak;

    quarantineGroup(group, false);
    long after = totalRisk();
    liftQuarantine(group);
    group->zeroStreak = oldStreak;

    return (int)(before - after);
    // TODO: spec 3.3 - quarantine group tentatively and calculate the total risk before and after
    // The difference is impact
    // Everything must be exactly as before afterwards.
}

void Outbreak::runCommand(const std::string &line, std::ostream &log)
{
    std::vector<std::string> tokens = parseInputLine(line);
    if (tokens.empty() || tokens[0][0] == '#')
        return;

    const std::string &cmd = tokens[0];

    if(cmd == "INFECT"){
        int id = std::stoi(tokens[2]);
        Person *p = getPerson(id);
        if(p == nullptr) return;
        if(infect(p)){
            log << p->name << " infected on day " << day << "." << std::endl;
        }
        else{
            log << p->name << " ignored (" << statusToString(p->status) << ")." << std::endl;
        }
        refreshTriage();
    }
    else if(cmd == "ISOLATE"){
        int id = std::stoi(tokens[2]);
        Person *p = getPerson(id);
        if(p == nullptr) return;
        if(isolate(p)){
            log << p->name << " isolated." << std::endl;
        }
        else{
            log << p->name << " ignored." << std::endl;
        }
        refreshTriage();
    }
    else if(cmd == "RELEASE"){
        int id = std::stoi(tokens[2]);
        Person *p = getPerson(id);
        if(p == nullptr) return;
        if(release(p)){
            log << p->name << " released." << std::endl;
        }
        else{
            log << p->name << " ignored." << std::endl;
        }
        refreshTriage();
    }
    else if(cmd == "ISOLATE_TOP"){
        int k = std::stoi(tokens[1]);
        std::vector<Person *> iso = isolateTop(k);
        log << "Isolated:";
        for(size_t i = 0; i < iso.size(); i++){
            log << " " << iso[i]->name;
        }
        log << std::endl;
        refreshTriage();
    }
    else if(cmd == "QUARANTINE"){
        const std::string &groupId = tokens[2];
        GroupNode *g = findGroup(groupId);
        if(g == nullptr){
            log << "Unknown group " << groupId << "." << std::endl;
        }
        else{
            quarantineGroup(g, true);
            log << "Quarantined group " << groupId << "." << std::endl;
            refreshTriage();
        }
    }
    else if(cmd == "LIFT"){
        const std::string &groupId = tokens[1];
        GroupNode *g = findGroup(groupId);
        if(g == nullptr){
            log << "Unknown group " << groupId << "." << std::endl;
        }
        else if(g->quarantined){
            liftQuarantine(g);
            log << "Lifted " << groupId << "." << std::endl;
            refreshTriage();
        }
        else{
            log << groupId << " is not quarantined." << std::endl;
            refreshTriage();
        }
    }
    else if(cmd == "MOVE"){
        int id = std::stoi(tokens[2]);
        const std::string &groupId = tokens[3];
        Person *p = getPerson(id);
        GroupNode *g = findGroup(groupId);
        if(p == nullptr || g == nullptr) return;
        MoveResult res = movePerson(p, g);
        if(res.outcome == MoveResult::MOVED){
            log << p->name << " moved to " << groupId << "." << std::endl;
        }
        else if(res.outcome == MoveResult::CANNOT_LEAVE){
            log << p->name << " cannot leave " << res.blockingGroup->groupId << " (quarantined)." << std::endl;
        }
        else{
            log << p->name << " cannot move into " << res.blockingGroup->groupId << " (quarantined)." << std::endl;
        }
        refreshTriage();
    }
    else if(cmd == "ADVANCE"){
        int n = std::stoi(tokens[1]);
        for(int i = 0; i < n; i++){
            advanceDay(log);
        }
    }
    else if(cmd == "RISK"){
        int id = std::stoi(tokens[2]);
        Person *p = getPerson(id);
        if(p == nullptr) return;
        if(p->isEligible()){
            int eR = exposure(id, 0);
            int eW = exposure(id, 1);
            int eS = exposure(id, 2);
            int r = eR + eW + eS;
            log << "Risk of " << p->name << ": " << r << " [R:" << eR << " W:" << eW << " S:" << eS << "]" << std::endl;
        }
        else{
            log << "Risk of " << p->name << ": none (" << statusToString(p->status)
                << (p->isolated ? ", isolated" : "") << ")" << std::endl;
        }
    }
    else if(cmd == "TOP"){
        int k = std::stoi(tokens[1]);
        std::vector<const TriageNode *> topNodes = triage.top(k);
        log << "Top " << k << ":";
        for(size_t i = 0; i < topNodes.size(); i++){
            log << " " << topNodes[i]->name << ":" << topNodes[i]->risk;
        }
        log << std::endl;
    }
    else if(cmd == "RANK"){
        int id = std::stoi(tokens[2]);
        Person *p = getPerson(id);
        if(p == nullptr) return;
        int r = p->inTriage ? triage.rank(p->triageKey, p->id) : -1;
        if(r > 0){
            log << "Rank of " << p->name << ": " << r << std::endl;
        }
        else{
            log << "Rank of " << p->name << ": none" << std::endl;
        }
    }
    else if(cmd == "KTH"){
        int k = std::stoi(tokens[1]);
        const TriageNode *node = triage.kth(k);
        if(node != nullptr){
            log << "Kth " << k << ": " << node->name << ":" << node->risk << std::endl;
        }
        else{
            log << "Kth " << k << ": none" << std::endl;
        }
    }
    else if(cmd == "IMPACT"){
        const std::string &groupId = tokens[1];
        GroupNode *g = findGroup(groupId);
        if(g == nullptr){
            log << "Unknown group " << groupId << "." << std::endl;
        }
        else if(g->quarantined){
            log << groupId << " is already quarantined." << std::endl;
        }
        else{
            int r = impact(g);
            log << "Quarantining " << groupId << " would reduce total risk by " << r << "." << std::endl;
        }
    }

    // TODO: spec 3.1. Read the command, call the function that does its work, and write exactly
    // these lines. Commands that refer to a person have the keyword ID before the id: "RISK ID 9".
    // INFECT ID id        infect():       log << name << " infected on day " << day << "." << std::endl;
    //                                     log << name << " ignored (" << statusToString(status) << ")." << std::endl;
    // ISOLATE ID id       isolate():      log << name << " isolated." << std::endl;   / " ignored."
    // RELEASE ID id       release():      log << name << " released." << std::endl;   / " ignored."
    // ISOLATE_TOP k       isolateTop():   log << "Isolated:" << (" " << name for each) << std::endl;
    // QUARANTINE GROUP g  quarantineGroup(g, true):
    //                                     log << "Quarantined group " << groupId << "." << std::endl;
    // LIFT g              liftQuarantine(): log << "Lifted " << groupId << "." << std::endl;
    //                                     log << groupId << " is not quarantined." << std::endl;
    // MOVE ID id g        movePerson():   log << name << " moved to " << groupId << "." << std::endl;
    //                                     log << name << " cannot leave " << blockingId << " (quarantined)." << std::endl;
    //                                     log << name << " cannot move into " << blockingId << " (quarantined)." << std::endl;
    // ADVANCE n           advanceDay() n times (it writes the lines)
    // RISK ID id          log << "Risk of " << name << ": " << r << " [R:" << eR << " W:" << eW << " S:" << eS << "]" << std::endl;
    //   (not eligible)    log << "Risk of " << name << ": none (" << statusToString(status) << (", isolated" if isolated) << ")" << std::endl;
    // TOP k               log << "Top " << k << ":" << (" " << name << ":" << risk for each) << std::endl;
    // RANK ID id          log << "Rank of " << name << ": " << (rank or "none") << std::endl;
    // KTH k               log << "Kth " << k << ": " << (name << ":" << risk, or "none") << std::endl;
    // IMPACT g            impact():       log << "Quarantining " << groupId << " would reduce total risk by " << r << "." << std::endl;
    //                                     log << groupId << " is already quarantined." << std::endl;
    // Unknown group (QUARANTINE GROUP, LIFT, IMPACT):
    //                                     log << "Unknown group " << groupId << "." << std::endl;
    //
    // Refresh the Triage Tree after every command except ADVANCE (refreshes by itself),
    // RISK, TOP, RANK, KTH and IMPACT.
}

// ------------------------------------------------------------------ getters (given)

ContactTree &Outbreak::getTree(int index)
{
    if (index == 0)
        return residence;
    if (index == 1)
        return work;
    return school;
}
ContactTree &Outbreak::getTree(char letter) { return getTree(treeIndex(letter)); }
TriageAVL &Outbreak::getTriage() { return triage; }
Person *Outbreak::getPerson(int id) { return (id >= 0 && id < (int)people.size()) ? people[id] : nullptr; }
int Outbreak::getNumPeople() const { return (int)people.size(); }
int Outbreak::getDay() const { return day; }
Parameters &Outbreak::getParameters() { return params; }

Person *Outbreak::addPerson(const std::string &name)
{
    Person *person = new Person((int)people.size(), name);
    people.push_back(person);
    return person;
}

GroupNode *Outbreak::findGroup(const std::string &groupId)
{
    if (groupId.empty() || treeIndex(groupId[0]) < 0)
        return nullptr;
    return getTree(groupId[0]).findGroup(groupId);
}

// ------------------------------------------------------------------ loading (given)

void Outbreak::loadConfig(const std::string &filename)
{
    std::ifstream in(filename);
    if (!in)
    {
        std::cout << "[Config] " << "Cannot open " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(in, line))
    {
        std::vector<std::string> tokens = parseInputLine(stripComment(line));
        if (tokens.empty())
            continue;
        if (tokens.size() == 4 && tokens[0].size() == 1 && treeIndex(tokens[0][0]) >= 0)
        {
            LevelInfo level;
            level.name = tokens[2];
            level.weight = std::stoi(tokens[3]);
            getTree(tokens[0][0]).addLevel(level);
        }
        else if (tokens[0] == "INFECT_THRESHOLD")
            params.infectThreshold = std::stoi(tokens[1]);
        else if (tokens[0] == "RECOVERY_DAYS")
            params.recoveryDays = std::stoi(tokens[1]);
        else if (tokens[0] == "LIFT_DAYS")
            params.liftDays = std::stoi(tokens[1]);
    }
}

void Outbreak::loadNetwork(const std::string &filename)
{
    std::ifstream in(filename);
    if (!in)
    {
        std::cout << "[Network] " << "Cannot open " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(in, line))
    {
        std::vector<std::string> tokens = parseInputLine(stripComment(line));
        if (tokens.empty() || treeIndex(tokens[0][0]) < 0)
            continue;
        getTree(tokens[0][0]).insertGroupPath(tokens[0]);
    }
}

void Outbreak::loadPeople(const std::string &filename)
{
    std::ifstream in(filename);
    if (!in)
    {
        std::cout << "[People] " << "Cannot open " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(in, line))
    {
        std::vector<std::string> tokens = parseInputLine(stripComment(line));
        if (tokens.size() < 5)
            continue;
        Person *person = addPerson(tokens[1]);
        for (int i = 0; i < NUM_TREES; i++)
        {
            if (tokens[2 + i] == "-")
                continue;
            GroupNode *group = findGroup(tokens[2 + i]);
            if (group == nullptr)
                std::cout << "[People] " << "Unknown group " << tokens[2 + i] << std::endl;
            else
                getTree(i).attachPerson(person, group);
        }
    }
}

void Outbreak::runCommandsFile(const std::string &filename, const std::string &logFile)
{
    std::ifstream in(filename);
    std::ofstream log(logFile);
    if (!in)
    {
        std::cout << "[Commands] " << "Cannot open " << filename << std::endl;
        return;
    }
    std::string line;
    while (std::getline(in, line))
        runCommand(line, log);
}

// ------------------------------------------------------------------ output (given)

void Outbreak::writeOutputs(const std::string &networkFile, const std::string &triageFile) const
{
    std::ofstream networkOut(networkFile);
    residence.write(networkOut);
    work.write(networkOut);
    school.write(networkOut);

    std::ofstream triageOut(triageFile);
    std::vector<std::string> lines = triage.levelOrderLines();
    for (size_t i = 0; i < lines.size(); i++)
        triageOut << lines[i] << '\n';
}
