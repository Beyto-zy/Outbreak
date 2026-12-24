#ifndef TRIAGEAVL_H
#define TRIAGEAVL_H

#include <string>
#include <vector>
#include <iostream>

struct TriageNode
{
    int risk;         // key, part 1 (descending)
    int personId;     // key, part 2 (ascending)
    std::string name; // person's name, used only for output (names are unique)
    TriageNode *left;
    TriageNode *right;
    int height;       // empty subtree = 0, single node = 1
    int size;         // number of nodes in this subtree

    TriageNode(int risk, int personId, const std::string &name)
        : risk(risk), personId(personId), name(name), left(nullptr), right(nullptr), height(1), size(1) {}
};

// AVL tree ordered by (risk descending, personId ascending), augmented with subtree sizes
class TriageAVL
{
private:
    TriageNode *root;
    long rotations; // every single rotation counts 1 (a double rotation counts 2)

    static int height(TriageNode *node);
    static int size(TriageNode *node);
    static void update(TriageNode *node); // recompute height and size from the children
    static int balance(TriageNode *node); // height(left) - height(right)

    // true if (risk1, id1) comes before (risk2, id2) in triage order
    static bool comesBefore(int risk1, int id1, int risk2, int id2);

    // AVL rotations (increase `rotations`)
    TriageNode *rotateRight(TriageNode *node);
    TriageNode *rotateLeft(TriageNode *node);
    // Restore balance at node, return the new subtree root (spec 2.2)
    TriageNode *rebalance(TriageNode *node);

    // Recursive helpers - USE THEM
    TriageNode *insert(TriageNode *node, int risk, int personId, const std::string &name);
    TriageNode *remove(TriageNode *node, int risk, int personId);
    void top(TriageNode *node, int k, std::vector<const TriageNode *> &out) const;
    void destroy(TriageNode *node);

    void display(TriageNode *node, int depth, int state) const; // given

public:
    TriageAVL();
    ~TriageAVL();

    TriageAVL(const TriageAVL &) = delete;
    TriageAVL &operator=(const TriageAVL &) = delete;

    void insert(int risk, int personId, const std::string &name);
    void remove(int risk, int personId);

    int rank(int risk, int personId) const;           // in-order position, starts from 1, -1 if absent
    const TriageNode *kth(int k) const;               // k-th node in in-order (counts from 1), nullptr if out of range
    std::vector<const TriageNode *> top(int k) const; // first k nodes in in-order

    int height() const;
    int size() const;
    long rotationCount() const;
    const TriageNode *getRoot() const;

    std::vector<std::string> levelOrderLines() const; // spec 2.5
    void display() const;                              // given, for debugging
};

#endif
