#include "TriageAVL.h"
#include <queue>

TriageAVL::TriageAVL() : root(nullptr), rotations(0) {}

TriageAVL::~TriageAVL()
{
    destroy(root);
    // TODO: Free every node (use destroy)
}

void TriageAVL::destroy(TriageNode *node)
{
    if(node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
    // TODO: Free node and its subtrees
}

// GIVEN: no change needed
int TriageAVL::height(TriageNode *node) { return node ? node->height : 0; }
int TriageAVL::size(TriageNode *node) { return node ? node->size : 0; }

void TriageAVL::update(TriageNode *node)
{
    if(node == nullptr) return;
    int lh = height(node->left);
    int rh = height(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
    node->size = 1 + size(node->left) + size(node->right);
    // TODO: Recompute node->height and node->size from its children
}

int TriageAVL::balance(TriageNode *node)
{
    if(node == nullptr) return 0;
    return height(node->left) - height(node->right);
    // TODO: height(left) - height(right), 0 for nullptr
}

bool TriageAVL::comesBefore(int risk1, int id1, int risk2, int id2)
{
    if(risk1 != risk2) return risk1 > risk2;
    return id1 < id2;
    // TODO: higher risk first; equal risk -> smaller id first
}

TriageNode *TriageAVL::rotateRight(TriageNode *node)
{
    if(node == nullptr || node->left == nullptr){
        std::cout << "[Right Rotation] " << "Called on invalid node!" << std::endl;
        return node;
    }

    TriageNode *newRoot = node->left;
    node->left = newRoot->right;
    newRoot->right = node;

    update(node);
    update(newRoot);
    rotations++;
    return newRoot;
    // TODO: Right rotation; update heights and sizes
    // increase the rotations counter by 1
    // return the new subtree root
    // Use std::cout << "[Right Rotation] " << "Called on invalid node!" << std::endl;
}

TriageNode *TriageAVL::rotateLeft(TriageNode *node)
{
    if(node == nullptr || node->right == nullptr){
        std::cout << "[Left Rotation] " << "Called on invalid node!" << std::endl;
        return node;
    }

    TriageNode *newRoot = node->right;
    node->right = newRoot->left;
    newRoot->left = node;

    update(node);
    update(newRoot);
    rotations++;
    return newRoot;
    // TODO: Left rotation; update heights and sizes
    // increase the rotations counter by 1
    // return the new subtree root
    // Use std::cout << "[Left Rotation] " << "Called on invalid node!" << std::endl;
}

TriageNode *TriageAVL::rebalance(TriageNode *node)
{
    if(node == nullptr) return nullptr;

    update(node);
    int bal = balance(node);

    if(bal == 2){
        if(balance(node->left) >= 0) return rotateRight(node);
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }
    else if(bal == -2){
        if(balance(node->right) <= 0) return rotateLeft(node);
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
    // TODO: spec 2.2
    // update(node), then:
    // balance +2: balance(left) >= 0 -> right rotation, else left-right
    // balance -2: balance(right) <= 0 -> left rotation, else right-left
}

TriageNode *TriageAVL::insert(TriageNode *node, int risk, int personId, const std::string &name)
{
    if(node == nullptr) return new TriageNode(risk, personId, name);

    if(comesBefore(risk, personId, node->risk, node->personId)){
        node->left = insert(node->left, risk, personId, name);
    }
    else if(comesBefore(node->risk, node->personId, risk, personId)){
        node->right = insert(node->right, risk, personId, name);
    }
    else{
        return node;
    }

    return rebalance(node);
    // TODO: Recursive BST insertion by comesBefore, rebalance on the way back up
    // Create a new node with given parameters if given node is null
}

// GIVEN: no change needed
void TriageAVL::insert(int risk, int personId, const std::string &name)
{
    root = insert(root, risk, personId, name);
}

TriageNode *TriageAVL::remove(TriageNode *node, int risk, int personId)
{
    if(node == nullptr){
        std::cout << "[Remove] " << "Key not found: " << personId << ":" << risk << std::endl;
        return nullptr;
    }

    if(comesBefore(risk, personId, node->risk, node->personId)){
        node->left = remove(node->left, risk, personId);
    }
    else if(comesBefore(node->risk, node->personId, risk, personId)){
        node->right = remove(node->right, risk, personId);
    }
    else{
        if(node->left == nullptr || node->right == nullptr){
            TriageNode *child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            return child;
        }
        else{
            TriageNode *pred = node->left;
            while(pred->right != nullptr){
                pred = pred->right;
            }
            node->risk = pred->risk;
            node->personId = pred->personId;
            node->name = pred->name;
            node->left = remove(node->left, node->risk, node->personId);
        }
    }

    return rebalance(node);
    // TODO: Recursive deletion, rebalance on the way back up.
    // Two children: copy the in-order PREDECESSOR (right-most node of the left
    // subtree) into node (risk, personId AND name), then delete the predecessor
    // from the left subtree.
    // Use std::cout << "[Remove] " << "Key not found: " << personId << ":" << risk << std::endl;
}

// GIVEN: no change needed
void TriageAVL::remove(int risk, int personId)
{
    root = remove(root, risk, personId);
}

int TriageAVL::rank(int risk, int personId) const
{
    int r = 0;
    TriageNode *curr = root;

    while(curr != nullptr){
        if(comesBefore(risk, personId, curr->risk, curr->personId)){
            curr = curr->left;
        }
        else if(comesBefore(curr->risk, curr->personId, risk, personId)){
            r += size(curr->left) + 1;
            curr = curr->right;
        }
        else{
            return r + size(curr->left) + 1;
        }
    }

    return -1;
    // TODO: O(log n) using subtree sizes. First to be ranked has rank 1 (not 0 like arrays)
    // return -1 if the key is not in the tree
}

const TriageNode *TriageAVL::kth(int k) const
{
    if(k < 1 || k > size(root)) return nullptr;

    TriageNode *curr = root;
    while(curr != nullptr){
        int leftSize = size(curr->left);
        if(k == leftSize + 1) return curr;
        if(k <= leftSize){
            curr = curr->left;
        }
        else{
            k -= leftSize + 1;
            curr = curr->right;
        }
    }

    return nullptr;
    // TODO: O(log n) using subtree sizes. nullptr if k < 1 or k > size()
}

void TriageAVL::top(TriageNode *node, int k, std::vector<const TriageNode *> &out) const
{
    if(node == nullptr || k <= 0 || (int)out.size() >= k) return;

    top(node->left, k, out);
    if((int)out.size() >= k) return;

    out.push_back(node);
    if((int)out.size() >= k) return;

    top(node->right, k, out);
    // TODO: In-order traversal that stops as soon as out has k nodes
}

// GIVEN: no change needed
std::vector<const TriageNode *> TriageAVL::top(int k) const
{
    std::vector<const TriageNode *> out;
    top(root, k, out);
    return out;
}

std::vector<std::string> TriageAVL::levelOrderLines() const
{
    std::vector<std::string> lines;
    if(root == nullptr) return lines;

    std::queue<const TriageNode *> q;
    q.push(root);
    bool hasReal = true;

    while(hasReal){
        size_t levelSize = q.size();
        hasReal = false;
        std::string line;

        for(size_t i = 0; i < levelSize; i++){
            const TriageNode *curr = q.front();
            q.pop();

            if(i > 0) line += " ";

            if(curr == nullptr){
                line += "NULL";
            }
            else{
                line += curr->name + ":" + std::to_string(curr->risk);
                q.push(curr->left);
                q.push(curr->right);
                if(curr->left != nullptr || curr->right != nullptr) hasReal = true;
            }
        }

        lines.push_back(line);
    }

    // TODO: spec 2.5 - one string per level (exactly height() lines, none for an empty tree).
    // Entries "name:risk" or "NULL", separated by one space.
    // A level lists the two children of every REAL node of the level above, in order;
    // a missing child is "NULL". Nothing is written for the children of a NULL.
    // Hint: process the queue one level at a time (its size is the length of the level).
    return lines;
}

// GIVEN: no change needed
int TriageAVL::height() const { return height(root); }
int TriageAVL::size() const { return size(root); }
long TriageAVL::rotationCount() const { return rotations; }
const TriageNode *TriageAVL::getRoot() const { return root; }

void TriageAVL::display() const
{
    std::cout << "[Triage Tree]" << std::endl;
    if (root)
        display(root, 0, 0);
}

void TriageAVL::display(TriageNode *current, int depth, int state) const
{
    // Given: sideways print, left subtree on top
    if (current->left)
        display(current->left, depth + 1, 1);
    for (int i = 0; i < depth; i++)
        std::cout << "     ";
    if (state == 1)
        std::cout << "   ┌───";
    else if (state == 2)
        std::cout << "   └───";
    std::cout << "[" << current->name << ":" << current->risk << "] (h=" << current->height
              << ", s=" << current->size << ")" << std::endl;
    if (current->right)
        display(current->right, depth + 1, 2);
}
