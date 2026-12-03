// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"

/**
 * Function: add_node()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: add node to the graph unless it already exists
 */
bool DepGraph::add_node(const std::string& name) {
    // the node was found before passing the end
    if (requires_.find(name) != requires_.end()) {
        return false;
    }
    // the node was not found; add it
    else {
        requires_[name] = std::vector<std::string>();
        return true;
    }
}

/**
 * Function: add_edge()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: adds an edge from "from" to "to" unless "from"
 *              doesn't exist or the edge already exists
 */
bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    // "from" node does not exist
    if (requires_.find(from) == requires_.end()) {
        return false;
    }
    // iterate through each node that's associated or has an edge with "from"
    for (std::size_t i = 0; i < requires_[from].size(); i++) {
        // edge already exists between from and to
        if (requires_[from][i] == to) {
            return false;
        }
    }
    // edge doesnt exist, so add edge
    requires_[from].push_back(to);
    required_by_[to].push_back(from);
    return true;
}

/**
 * Function: has_node()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: finds if a graph has a node or not
 */
bool DepGraph::has_node(const std::string& name) const {
    // node was found
    if (requires_.find(name) != requires_.end()) {
        return true;
    }
    // node was not found
    else {
        return false;
    }
}

/**
 * Function: node_count()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: counts how many nodes are in the graph
 */
std::size_t DepGraph::node_count() const noexcept {
    return requires_.size();        // count = size
}

/**
 * Function: requirements()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: returns a list of requirements for a node in a graph
 *              or an empty list if it is not in the graph
 */
const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    static const std::vector<std::string> kNone;        // empty list

    // name is found as a graph node
    if (requires_.find(name) != requires_.end()) {
        return requires_.find(name)->second;            // return the stored list
    }
    return kNone;                                       // not found, so return an empty list
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    // TODO: DFS with three colors (white / gray = on the current path /
    // black = finished). Spec §6.2 gives the exact error strings, and
    // Appendix D traces the diamond.
    // Clues:
    //  * Keep a vector<string> path of the gray nodes: push_back when a node
    //    turns gray, pop_back when it turns black. When an edge reaches a
    //    gray node x, the cycle is the part of path from x to the end, then
    //    x again. Check yourself with a>b, a>c, c>a: the answer is
    //    "cycle: a -> c -> a" (b is already finished and must not appear).
    //  * Append a node to *out when it turns BLACK (after its requirements),
    //    never when it turns gray.
    //  * Order of checks for each edge: missing node, then gray (cycle),
    //    then white (visit). Black: skip, that is not a cycle.
    //  * Separators are exactly " -> " (space, dash, greater-than, space).
    (void)root;
    (void)out;
    *error = "not implemented";
    return false;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    // TODO: BFS over the reversed edges.
    // Clues:
    //  * Mark `name` itself as seen before you start, so a cycle can't add
    //    it to the result.
    //  * The order is by (distance, name). Easiest: sort each BFS level
    //    alphabetically before appending it. Sorting the whole result by
    //    name alone loses the nearest-first order.
    //  * std::queue<std::pair<std::string, int>> (node, distance) works, or
    //    process one level (a vector) at a time.
    (void)name;
    return {};
}
