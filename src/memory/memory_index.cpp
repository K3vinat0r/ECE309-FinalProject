// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

/**
 * Function: ~MemoryIndex()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: frees/destroys entire tree from the root
 */
MemoryIndex::~MemoryIndex() {
    destroy(root_);
}

/**
 * Function: insert()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Descrption: insert new node unless it already exists
 */
bool MemoryIndex::insert(MemoryRecord rec) {
    // empty tree
    if (root_ == nullptr){
        root_ = new Node{rec};
        root_->left = nullptr;
        root_->right = nullptr;
    }
    // tree with nodes
    else {
        Node* currentNode = root_;         // node to be inspected

        // go down the tree
        while (currentNode != nullptr) {
            // matches another node 
            if (rec.id == currentNode->rec.id){
                return false;
            }
            // inspect left side
            if (rec.id < currentNode->rec.id) {
                // end of subtree
                if (currentNode->left == nullptr) {
                    currentNode->left = new Node{rec};
                    break;
                } 
                // enter left subtree
                else {
                    currentNode = currentNode->left;
                }
            }
            // inspect right side
            else {
                // end of subtree
                if (currentNode->right == nullptr) {
                    currentNode->right = new Node{rec};
                    break;
                }
                // enter right subtree
                else {
                    currentNode = currentNode->right;
                }
            }
        }
    }
    count_++;       // node added
    return true;
}

/**
 * Function: find()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: search for the node in the tree
 */
const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    Node* currentNode = root_;  // node to be inspected

    // node didn't reach null
    while (currentNode != nullptr) {
        // node found
        if (currentNode->rec.id == id) {
            return &currentNode->rec;
        }
        // enter left subtree
        else if(id < currentNode->rec.id){
            currentNode = currentNode->left;
        }
        // enter right subtree
        else{
            currentNode = currentNode->right;
        }
    }

    return nullptr;             // node not found
}

bool MemoryIndex::remove(std::uint64_t id) {
    // TODO: leaf, one child, two children (use the in-order successor or
    // predecessor). Spec Appendix C draws all three.
    // Clue: the successor (leftmost node of the right subtree) has no left
    // child but MAY have a right child: that child takes its place.
    // Clue: --count_ exactly once per successful remove. Counting inside
    // the helper AND here double-counts the two-children case.
    // Clue: when the removed node is the root, root_ itself must change.
    (void)id;
    return false;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

/**
 * Function: height()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: returns height of the tree from the root
 */
std::size_t MemoryIndex::height() const {
    return heightOf(root_);
}

/**
 * Function: for_each_in_order()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: runs fn on every node of a tree, for each in order
 *              from smallest to largest
 */
void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    inOrder(root_, fn);
}

/**
 * Function: clear()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: empties the tree, leaving it null
 */
void MemoryIndex::clear() {
    destroy(root_);     
    root_ = nullptr;    // root still exists, but now is null
    count_ = 0;         // node count is now zero
}

/**
 * Function: heightOf()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: counts the nodes of each subtree to
 *              to find the highest path at a given node
 */
std::size_t MemoryIndex::heightOf(const Node* node) {
    // empty tree
    if (node == nullptr) {
        return 0;
    }

    // take height on both sides of the tree
    std::size_t leftHeight = heightOf(node->left);
    std::size_t rightHeight = heightOf(node->right);

    // left subtree is longer
    if (leftHeight > rightHeight) {
        return leftHeight + 1;
    }
    // right subtree is longer
    else {
        return rightHeight + 1;
    }
}

/**
 * Function: inOrder()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: visits every node in a tree from smallest to largest
 */
void MemoryIndex::inOrder(const Node* node, const std::function<void(const MemoryRecord&)>& fn) {
    // empty tree
    if (node == nullptr) return;

    // left subtree
    if (node->left != nullptr){
        inOrder(node->left, fn);
    }

    fn(node->rec);      // this node

    // right subtree
    if (node->right != nullptr) {
        inOrder(node->right, fn);
    }
}

/**
 * Function: destroy()
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: deletes all nodes in a tree
 */
void MemoryIndex::destroy(Node* node) {
    // reached end
    if (node == nullptr) return;

    // go into left subtree to destroy
    if (node->left != nullptr){
        destroy(node->left);
    }

    // go into right subtree to destroy
    if (node->right != nullptr){
        destroy(node->right);
    }

    delete node;        // delete current node
}