// src/policy/policy_chain.cpp — YOU IMPLEMENT. Spec §5.3.

#include "policy/policy_chain.h"

#include <utility>

/**
 * Function: PolicyChain::add()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: add the given policy to the chain unless it is empty
 */
bool PolicyChain::add(std::unique_ptr<Policy> child) {
    // child is null
    if (child == nullptr) {
        return false;
    }
    // child is not null
    else {
        children_.push_back(std::move(child));
        return true;
    }
}

std::size_t PolicyChain::size() const noexcept { return children_.size(); }

/**
 * Function: PolicyChain::evaluate()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: it checks if commands from policies are denied,
 *              asked for, or allowed, in that order
 */
Decision PolicyChain::evaluate(const CommandRequest& req) {
    // empty chain is denied
    if (children_.empty()) {
        return Decision::deny("denied: empty chain", name());
    }

    Decision ask;
    bool decisionMade = false;                          // decision wasn't made yet

    // go through the policies
    for (const auto& child : children_) {
        Decision childDecision = child->evaluate(req);  // child's decision
        // child's decision was to deny
        if (childDecision.kind == Decision::Kind::Deny) {
            return childDecision;
        }
        // does the child decision match the ask value
        else if ((childDecision.kind == Decision::Kind::Ask) && (!decisionMade)) {
            ask = childDecision;
            decisionMade = true;                        // decision is now made
        }
    }

    // return what decision was made/asked
    if (decisionMade) { return ask; }

    // no problems were found, so all policies went through
    return Decision::allow("allowed: all policies went through", name());
}
