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

Decision PolicyChain::evaluate(const CommandRequest& req) {
    // TODO
    // Clues:
    //  * Handle the empty chain before the loop (Deny, policy "chain").
    //  * Loop with  for (const auto& child : children_)  (the & matters:
    //    unique_ptr can't be copied) and call child->evaluate(req).
    //  * Don't keep a "most restrictive so far" maximum: that returns the
    //    LAST Ask. Instead: return a Deny the moment you see one; remember
    //    only the FIRST Ask; after the loop return that Ask if there was one.
    //  * The enum is nested: write Decision::Kind::Deny, not Deny or
    //    Decision::Deny.
    (void)req;
    return Decision::deny("not implemented", name());
}
