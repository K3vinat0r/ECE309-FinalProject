// src/skills/dep_graph.cpp — YOU IMPLEMENT. Spec §6.2.

#include "skills/dep_graph.h"
#include <algorithm>
#include <queue>
#include <unordered_set>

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

/**
 * Function: order_from()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: gives the order to load a node and everything it requires,
 *              each after its requirements. fails with an error if the node
 *              is unknown, a requirement is missing, or there is a cycle
 */
bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    std::unordered_map<std::string, int> color;         // state of the node: 0 white (not visited), 1 gray (visited, in progress), 2 black (complete)
    std::vector<std::string> path;                      // for nodes in progress

    // the root is not in the graph
    if (!has_node(root)) {
        *error = "unknown: " + root;
        return false;
    }

    out->clear();                                       // empty the list of old entries
    return dfs(root, color, path, out, error);          // continue to dfs() helper function
}

/**
 * Function: dependents()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: lists every skill that needs a node, directly or through
 *              other skills. closest ones come first, and ones at the same
 *              distance are in alphabetical order
 */
std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    std::queue<std::pair<std::string, int>> frontier;       // (node, distance)
    std::unordered_set<std::string> discovered;
    std::vector<std::pair<int, std::string>> found;         // (distance, node) for sorting

    discovered.insert(name);                                // so a cycle can't add name itself
    frontier.push({name, 0});

    // keep checking until the queue is empty
    while (!frontier.empty()) {
        std::pair<std::string, int> n = frontier.front();
        frontier.pop();

        auto it = required_by_.find(n.first);
        // something requires n
        if (it != required_by_.end()) {
            // for each j that requires n
            for (const std::string& j : it->second) {
                // first time seeing j
                if (discovered.find(j) == discovered.end()) {
                    frontier.push({j, n.second + 1});
                    discovered.insert(j);
                    found.push_back({n.second + 1, j});
                }
            }
        }
    }
    std::sort(found.begin(), found.end());                  // nearest first, then alphabetical

    std::vector<std::string> result;
    // keep just the names
    for (const auto& f : found) {
        result.push_back(f.second);
    }
    return result;
}

/**
 * Function: dfs()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: goes as deep as it can through a node's requirements before
 *              trying the next one. a node is marked in progress while its
 *              requirements are being loaded, so reaching it again means a cycle.
 *              each node goes into the load order once all its requirements are in
 */
bool DepGraph::dfs(const std::string& node, std::unordered_map<std::string, int>& color,
        std::vector<std::string>& path, std::vector<std::string>* out,
        std::string* error) const {
    // the node doesn't exist in the graph
    if (requires_.find(node) == requires_.end()) {
        *error = "missing: " + node + " (required by " + path.back() + ")";
        return false;
    }
    // gray, so it's a cycle
    if (color[node] == 1) {
        std::string message = "cycle: ";    // start of message
        bool started = false;
        // go through every node in the path
        for (std::size_t i = 0; i < path.size(); i++) {
            // the path started, and it's with the node given
            if (path[i] == node) {
                started = true;
            }
            // continue path after it started
            if (started) {
                message += path[i] + " -> ";
            }
        }
        message += node;                    // completes cycle to the start node
        
        *error = message;                   // total output message
        return false;
    }
    // white, so node wasn't visited yet
    if (color[node] == 0) {
        color[node] = 1;                    // gray, so now visited and in progress
        path.push_back(node);               // part of path now

        // go through each node requirement until one runs into an error
        for (const std::string& adjV : requirements(node)) {
            bool ok = dfs(adjV, color, path, out, error);
            // an error occured
            if (ok == false) {
                return false;
            }
        }

        path.pop_back();                    // node now leaves the path
        color[node] = 2;                    // black, so all node's requirements were visited
        out->push_back(node);               // node now added to the list
    }
    return true;
}
