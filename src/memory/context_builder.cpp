// src/memory/context_builder.cpp — YOU IMPLEMENT. Spec §4.4.

#include "memory/context_builder.h"
#include "util/min_heap.h"

/**
 * Function: select_context()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 1, 2026
 * Description: maintains token budget by removing messages
 */
ContextPlan select_context(const std::vector<ContextItem>& items,
                           std::size_t budget, std::size_t keep_recent) {
    MinHeap<std::pair<int, std::size_t>> heap;
    std::size_t totalTokens = 0;                // sum of tokens
    std::size_t firstRecentIndex = 0;           // start index of "the last keep_recent items"
    std::vector<bool> keep(items.size(), true); // messages that are kept (false is not)
    ContextPlan plan;

    // take sum of tokens from items
    for (std::size_t i = 0; i < items.size(); i++) {
        totalTokens += items[i].tokens;
    }

    // index stays 0 unless size is larger than keep_recent
    if (items.size() > keep_recent) {
        firstRecentIndex = items.size() - keep_recent;
    }

    // keep everything if under budgert
    if (totalTokens <= budget) {
        for (std::size_t i = 0; i < items.size(); i++) {
            plan.keep.push_back(i);
        }
        plan.total_tokens = totalTokens;
        return plan;
    }
    // else, push unprotected items onto the heap
    else {
        for (std::size_t i = 0; i < firstRecentIndex; i++) {
            if (items[i].role != Role::System && !items[i].pinned) {
                heap.push({drop_rank(items[i].role), i});
            }
        }
    }

    // messages dropped until the total fits or the heap is empty 
    while (totalTokens > budget && !heap.empty()) {
        std::size_t dropOldest = heap.top().second; // message to be dropped (oldest)
        heap.pop();
        keep[dropOldest] = false;
        totalTokens -= items[dropOldest].tokens;
    }

    // find which tokens are kept and count them
    for (std::size_t i = 0; i < items.size(); i++) {
        // kept token found
        if (keep[i] == true) {
            plan.keep.push_back(i);
            plan.total_tokens += items[i].tokens;
        }
    }

    plan.over_budget = plan.total_tokens > budget;  // true if >, false if <=

    return plan;
}
