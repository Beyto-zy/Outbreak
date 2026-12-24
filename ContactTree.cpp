#include "ContactTree.h"
#include <sstream>

ContactTree::ContactTree(char letter) : letter(letter), root(nullptr) {}

ContactTree::~ContactTree()
{
    destroy(root);
    // TODO: Free every node of the tree (use destroy)
}

void ContactTree::destroy(GroupNode *node)
{
    if(node == nullptr) return;
    GroupNode *curr = node->firstChild;
    while(curr != nullptr){
        GroupNode *next = curr->nextSibling;
        destroy(curr);
        curr = next;
    }
    delete node;
    // TODO: Free node and all its descendants.
    // Walk a children list with a loop and recurse only into each child.
}


// ------------------------------------------------------------------  fully given helpers
char ContactTree::getLetter() const { return letter; }
GroupNode *ContactTree::getRoot() const { return root; }

void ContactTree::addLevel(const LevelInfo &level) { levels.push_back(level); }
const LevelInfo &ContactTree::getLevel(int depth) const { return levels.at(depth); }
int ContactTree::leafDepth() const { return (int)levels.size() - 1; }

std::vector<std::string> ContactTree::splitPath(const std::string &groupId)
{
    std::vector<std::string> parts;
    std::string path = groupId.substr(groupId.find(':') + 1);
    std::stringstream stream(path);
    std::string part;
    while (std::getline(stream, part, '/'))
        parts.push_back(part);
    return parts;
}

// ------------------------------------------------------------------ linked list helpers

static bool comesBefore(const GroupNode* a, const GroupNode* b){
    if(a->isPerson()){
        return a->person->id < b->person->id;
    }
    else{
        return a->name < b->name;
    }
}

void ContactTree::insertChildSorted(GroupNode *parent, GroupNode *child)
{
    if(parent == nullptr || child == nullptr) return;

    child->parent = parent;
    child->nextSibling = nullptr;

    if(parent->firstChild == nullptr || comesBefore(child, parent->firstChild)){
        child->nextSibling = parent->firstChild;
        parent->firstChild = child;
        return;
    }
    
    GroupNode *curr = parent->firstChild;
    while(curr->nextSibling != nullptr && comesBefore(curr->nextSibling, child)){
        curr = curr->nextSibling;
    }

    child->nextSibling = curr->nextSibling;
    curr->nextSibling = child;
    // TODO: Insert child into parent's children list at its sorted position (spec 1.2).
    // Group children: ascending name. Person children: ascending person id.
    // Handle the new head (firstChild), the middle and the end. Set child->parent.
}

void ContactTree::unlinkChild(GroupNode *child)
{

    if(child == nullptr || child->parent == nullptr) return;
    
    GroupNode *parent = child->parent;

    if(parent->firstChild == child){
        parent->firstChild = child->nextSibling;

    }
    else{
        GroupNode *curr = parent->firstChild;
        while(curr->nextSibling != nullptr && curr->nextSibling != child){
            curr = curr->nextSibling;
        }
        if(curr->nextSibling == child){
            curr->nextSibling = child->nextSibling;     
        }
    }
    
    child->parent = nullptr;
    child->nextSibling = nullptr;
    // TODO: Remove child from its parent's children list (head, middle or end).
    // Set child->parent and child->nextSibling to nullptr. Do NOT delete it here.

}

GroupNode *ContactTree::findChildByName(GroupNode *parent, const std::string &name) const
{
    if(parent == nullptr) return nullptr;

    GroupNode *curr = parent->firstChild;
    
    while(curr != nullptr){
        if(!curr->isPerson()){
            if(curr->name == name) return curr;
        }
        curr = curr->nextSibling;
    }

    return nullptr;

    // TODO: Walk parent's children list and return the GROUP child named `name`
}

// ------------------------------------------------------------------ construction and search

GroupNode *ContactTree::insertGroupPath(const std::string &groupId)
{
    if (groupId.empty() || groupId[0] != letter) return nullptr;

    size_t pos = groupId.find(':');
    if (pos == std::string::npos) return nullptr;
    pos += 1;

    GroupNode *curr = nullptr;
    int depth = 0;

    while (pos < groupId.length()) {
        size_t nextSlash = groupId.find('/', pos);
        std::string part;
        if (nextSlash == std::string::npos) {
            part = groupId.substr(pos);
            pos = groupId.length();
        } 
        else {
            part = groupId.substr(pos, nextSlash - pos);
            pos = nextSlash + 1;
        }

        if (depth == 0) {
            if (root == nullptr) {
                std::string rootId = std::string(1, letter) + ":" + part;
                root = new GroupNode(part, rootId, letter, 0, nullptr);
            } else if (root->name != part) {
                std::cout << "[Network] " << "Tree " << letter << " already has a root" << std::endl;
                return nullptr;
            }
            curr = root;
        } 
        else {
            GroupNode *child = findChildByName(curr, part);
            if (child == nullptr) {
                std::string childId = curr->groupId + "/" + part;
                child = new GroupNode(part, childId, letter, depth, curr);
                insertChildSorted(curr, child);
            }
            curr = child;
        }
        depth++;
    }

    return curr;
    // TODO: Create every missing group on the path and return the last one.
    // Use splitPath(groupId) to get the names on the path, e.g.
    // "R:Ankara/Cankaya/B12" -> {"Ankara", "Cankaya", "B12"}.
    // Walk down from the root; create a node for every name that does not exist yet.
    // A new node's groupId is its parent's groupId + "/" + its name
    // (the root's groupId is the tree letter + ":" + its name, e.g. "R:Ankara").
    // Each tree has a single root. If the group already exists, just return it.
    // If the path starts with a different root name, create nothing, print error and return nullptr:
    // Use std::cout << "[Network] " << "Tree " << letter << " already has a root" << std::endl;
}

GroupNode *ContactTree::findGroup(const std::string &groupId) const
{
    if(groupId.empty() || groupId[0] != letter || root == nullptr) return nullptr;

    size_t pos = groupId.find(':');
    if(pos == std::string::npos) return nullptr;
    pos += 1;
    
    GroupNode *curr = root;
    bool isRoot = true;

    while(pos < groupId.length()){
        size_t nextSlash = groupId.find('/', pos);
        std::string part;
        if(nextSlash == std::string::npos){
            part = groupId.substr(pos);
            pos = groupId.length();
        }

        else{
            part = groupId.substr(pos, nextSlash - pos);
            pos = nextSlash + 1;
        }

        if(isRoot){
            if(root->name != part) return nullptr;
            isRoot = false;
        }
        else{
            curr = findChildByName(curr, part);
            if(curr == nullptr) return nullptr;
        }
    }
    // TODO: Follow the path from the root using findChildByName.
    // Return nullptr if any part is missing or the tree letter does not match.
    return curr;
}

// ------------------------------------------------------------------ people

void ContactTree::attachPerson(Person *person, GroupNode *group)
{
    if(person == nullptr || group == nullptr) return;

    if(group->depth != leafDepth()){
        std::cout << "[Attach] " << "People can only join groups at depth " << leafDepth() << std::endl;
        return;
    }

    std::string leafId = "#" + std::to_string(person->id);
    GroupNode *leaf = new GroupNode(person->name, leafId, letter, group->depth + 1, group, person);

    insertChildSorted(group, leaf);
    person->leaf[treeIndex(letter)] = leaf;

    for(GroupNode *curr = group; curr != nullptr; curr = curr->parent){
        curr->count++;
        if(person->status == INFECTED){
            curr->inf++;
            if(person->isFree()){
                curr->freeInf++;
            }
        }
    }

    if(person->status == INFECTED && person->isAtHome() && letter == 'R'){
        group->quarInf++;
    }
    // TODO:
    // - create a leaf node for person under group (groupId "#<id>", name = person's name)
    // - insert it at its sorted position
    // - store it in person's leaf list according to the tree index
    // - increase the people count by 1 on the path
    // - if the person is infected, add them to the infection counters on the path (spec 1.4)
    // Use std::cout << "[Attach] " << "People can only join groups at depth " << leafDepth() << std::endl;
}

void ContactTree::detachPerson(Person *person)
{
    if(person == nullptr) return;

    int idx = treeIndex(letter);
    GroupNode *leaf = person->leaf[idx];
    if(leaf == nullptr) return;

    GroupNode *group = leaf->parent;

    if(person->status == INFECTED && person->isAtHome() && letter == 'R' && group != nullptr){
        group->quarInf--;
    }

    for(GroupNode *curr = group; curr != nullptr; curr = curr->parent){
        curr->count--;
        if (person->status == INFECTED) {
            curr->inf--;
            if (person->isFree()) {
                curr->freeInf--;
            }
        }
    }

    unlinkChild(leaf);
    delete leaf;
    person->leaf[idx] = nullptr;
    // TODO: if the person is infected, take them out of the infection counters on the path (spec 1.4),
    // decrease the people count by 1 on the path, unlink and free the leaf,
    // set the person's leaf in this tree to nullptr. Nothing happens if person has no leaf in this tree.
}

// ------------------------------------------------------------------ quarantine helpers

void ContactTree::collectMembers(GroupNode *node, std::vector<Person *> &out) const
{
    if(node == nullptr) return;
    if(node->isPerson()){
        out.push_back(node->person);
        return;
    }
    for(GroupNode *curr = node->firstChild; curr != nullptr; curr = curr->nextSibling) {
        collectMembers(curr, out);
    }

    // TODO: subtree traversal; append every person leaf below node to out in pre-order
}

// GIVEN: already implemented,  no change needed
std::vector<Person *> ContactTree::members(GroupNode *group) const
{
    std::vector<Person *> out;
    if (group != nullptr)
        collectMembers(group, out);
    return out;
}

GroupNode *ContactTree::nearestQuarantined(GroupNode *group) const
{
    GroupNode *curr = group;
    while(curr != nullptr){
        if(curr->quarantined) return curr;
        curr = curr->parent;
    }
    return nullptr;
    // TODO: group itself or its nearest quarantined ancestor, nullptr if none
}

bool ContactTree::isCascade(GroupNode *group) const
{
    if(group == nullptr) return false;
    int total = 0;
    int quar = 0;
    for(GroupNode *curr = group->firstChild; curr != nullptr; curr = curr->nextSibling){
        if(!curr->isPerson()){
            total++;
            if(curr->quarantined) quar++;
        }
    }
    return total > 0 && quar * 2 > total;
    // TODO: true if group has at least one child group and
    // strictly more than half of its child groups are quarantined
}

// ------------------------------------------------------------------ risk

int ContactTree::exposure(const Person *person) const
{
    if(person == nullptr || person->isolated) return 0;

    GroupNode *leaf = person->leaf[treeIndex(letter)];
    if(leaf == nullptr) return 0;

    GroupNode *v1 = leaf->parent;
    int total = 0;
    int prev = 0;
    GroupNode *start = nullptr;

    if(letter == 'R'){
        total = getLevel(v1->depth).weight * (v1->freeInf + v1->quarInf);
        if(person->isAtHome()) return total;
        prev = v1->freeInf;
        start = v1->parent;
    }
    else{
        if(person->isAtHome()) return 0;
        total = 0;
        prev = 0;
        start = v1;
    }

    for(GroupNode *v = start; v != nullptr; v = v->parent){
        total += getLevel(v->depth).weight * (v->freeInf - prev);
        prev = v->freeInf;
    }

    return total;

    // TODO: spec 1.4 (the exposure walk). 
    // Return 0 if person has no leaf in this tree.
}

// ------------------------------------------------------------------ traversals

void ContactTree::preorder(GroupNode *node, std::vector<GroupNode *> &out) const
{
    if(node == nullptr) return;
    out.push_back(node);
    for(GroupNode *curr = node->firstChild; curr != nullptr; curr = curr->nextSibling){
        preorder(curr, out);
    }
    // TODO: node, then each child in list order (recursively)
}

void ContactTree::postorderGroups(GroupNode *node, std::vector<GroupNode *> &out) const
{
    if(node == nullptr || node->isPerson()) return;
    for(GroupNode *curr = node->firstChild; curr != nullptr; curr = curr->nextSibling){
        if(!curr->isPerson()){
            postorderGroups(curr, out);
        }
    }
    out.push_back(node);
    // TODO: each child GROUP in list order (recursively), then node. Skip person leaves.
}

// GIVEN: already implemented,  no change needed
std::vector<GroupNode *> ContactTree::preorder() const
{
    std::vector<GroupNode *> out;
    if (root)
        preorder(root, out);
    return out;
}
// GIVEN: already implemented,  no change needed
std::vector<GroupNode *> ContactTree::postorderGroups() const
{
    std::vector<GroupNode *> out;
    if (root)
        postorderGroups(root, out);
    return out;
}

// ------------------------------------------------------------------ output (given)

void ContactTree::write(std::ostream &out) const
{
    // Given: writes this tree to current_network.txt (spec 1.7)
    std::vector<GroupNode *> nodes = preorder();
    for (size_t i = 0; i < nodes.size(); i++)
    {
        GroupNode *node = nodes[i];
        out << std::string(node->depth * 2, ' ');
        if (node->isPerson())
        {
            const Person *person = node->person;
            out << "#" << person->id << " " << person->name << " " << statusToString(person->status);
            if (person->isolated)
                out << " ISOLATED";
            else if (person->quarantineCount > 0)
                out << " HOME";
        }
        else
        {
            out << (node->depth == 0 ? node->groupId : node->name) << " count=" << node->count
                << " inf=" << node->inf << " freeInf=" << node->freeInf;
            if (letter == 'R' && node->depth == leafDepth())
                out << " quarInf=" << node->quarInf;
            if (node->quarantined)
                out << (node->manual ? " QUARANTINED (manual)" : " QUARANTINED");
        }
        out << '\n';
    }
}

void ContactTree::display() const
{
    // Given
    std::cout << "[Tree " << letter << "]" << std::endl;
    if (root)
        display(root);
}

void ContactTree::display(GroupNode *node) const
{
    // Given: prints the tree to the terminal (red = infected and free, yellow = at home, blue = isolated)
    for (GroupNode *current = node; current; current = current->nextSibling)
    {
        std::cout << std::string(current->depth * 4, ' ');
        if (current->isPerson())
        {
            const Person *person = current->person;
            std::string color = person->isolated ? "\033[34m" : (person->quarantineCount > 0 ? "\033[33m" : "");
            if (person->status == INFECTED && person->isFree())
                color = "\033[31m";
            std::cout << color << "#" << person->id << " " << person->name << " " << statusToString(person->status)
                      << (person->isolated ? " ISOLATED" : (person->quarantineCount > 0 ? " HOME" : "")) << "\033[0m"
                      << std::endl;
        }
        else
        {
            std::cout << "[" << current->name << "] count=" << current->count << " inf=" << current->inf
                      << " freeInf=" << current->freeInf
                      << (current->quarantined ? (current->manual ? " QUARANTINED (manual)" : " QUARANTINED") : "")
                      << std::endl;
        }
        if (current->firstChild)
            display(current->firstChild);
    }
}
