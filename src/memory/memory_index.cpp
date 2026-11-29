// src/memory/memory_index.cpp — YOU IMPLEMENT. Spec §4.3.

#include "memory/memory_index.h"

MemoryIndex::~MemoryIndex() {
    // TODO: free every node (post-order: both children before the node).
    (void)root_;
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
        Node* currNode = root_;         // node to be inspected

        // go down the tree
        while (currNode != nullptr) {
            // matches another node 
            if (rec.id == currNode->rec.id){
                return false;
            }
            // inspect left side
            if (rec.id < currNode->rec.id) {
                // end of subtree
                if (currNode->left == nullptr) {
                    currNode->left = new Node{rec};
                    break;
                } 
                // enter left subtree
                else {
                    currNode = currNode->left;
                }
            }
            // inspect right side
            else {
                // end of subtree
                if (currNode->right == nullptr) {
                    currNode->right = new Node{rec};
                    break;
                }
                // enter right subtree
                else {
                    currNode = currNode->right;
                }
            }
        }
    }
    count_++;       // node added
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    // TODO
    (void)id;
    return nullptr;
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

std::size_t MemoryIndex::height() const {
    // TODO: empty tree = 0, one node = 1, otherwise 1 + the taller child.
    return 0;
}

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    // TODO: left subtree, then fn(node->rec), then right subtree.
    (void)fn;
}

void MemoryIndex::clear() {
    // TODO
    // Clue: after freeing the nodes, set root_ = nullptr and count_ = 0, or
    // the destructor frees them a second time.
}
