// src/policy/policies.cpp — YOU IMPLEMENT. Spec §5.2.

#include "policy/policies.h"

#include <utility>

/**
 * Function: AllowlistPolicy::AllowlistPolicy()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: saves the programs given into a list
 */
AllowlistPolicy::AllowlistPolicy(const std::vector<std::string>& programs)
    : programs_(programs.begin(), programs.end()) {}

/**
 * Function: AllowlistPolicy::evaluate()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: checks if the programs are on the allowed list
 */
Decision AllowlistPolicy::evaluate(const CommandRequest& req) {
    // program is found in the allowed list before going past the end
    if (programs_.find(req.program) != programs_.end()) {
        return Decision::allow("program is allowed", name());
    }
    // program was not found in the allowed list
    else {
        return Decision::deny("program is NOT allowed", name());
    }
}

ArgumentPatternPolicy::ArgumentPatternPolicy(std::vector<std::string> patterns)
    : patterns_(std::move(patterns)) {}

/**
 * Function: ArgumentPatternPolicy::evaluate()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: detect and deny blocked patterns
 */
Decision ArgumentPatternPolicy::evaluate(const CommandRequest& req) {
    std::string line = req.command_line();      

    // check through all patterns
    for (std::size_t i = 0; i < patterns_.size(); i++) {
        // skip over empty patterns
        if (patterns_[i].empty()) {
            continue;
        }
        // pattern is found
        if (line.find(patterns_[i]) != std::string::npos) {
            return Decision::deny("blocked pattern found", name());
        }
    }
    // no patterns were found
    return Decision::allow("no blocked patterns were found", name());
}

/**
 * Function: ConfirmPolicy::ConfirmPolicy()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: saves the programs that need to be confirmed
 */
ConfirmPolicy::ConfirmPolicy(const std::vector<std::string>& programs)
    : programs_(programs.begin(), programs.end()) {}

/**
 * Function: ConfirmPolicy::evaluate()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: search for programs needing confirmation
 */
Decision ConfirmPolicy::evaluate(const CommandRequest& req) {
    // search through programs for one requested for confirmation
    for (auto it = programs_.begin(); it != programs_.end(); it++) {
        // requested program was found
        if (*it == req.program) {
            return Decision::ask("program needs confirmation", name());
        }
    }
    // no programs found needing confirmation
    return Decision::allow("programs are clear", name());
}

RateLimitPolicy::RateLimitPolicy(std::size_t max_commands, double window_seconds, const Clock& clock)
    : max_(max_commands), window_(window_seconds), clock_(clock) {}

Decision RateLimitPolicy::evaluate(const CommandRequest& req) {
    // TODO: drop timestamps that left the window, then decide.
    // Clues, in order:
    //  1. now = clock_.now_seconds().
    //  2. While the queue is NOT empty and its front timestamp has left the
    //     window, pop it. A timestamp s is still INSIDE when now - s < window_,
    //     so it has left when now - s >= window_ (exactly window_ seconds old
    //     counts as gone). Calling front() on an empty queue is undefined
    //     behavior (UBSan says "misaligned address"): check empty() first.
    //  3. If the queue already holds max_ timestamps: Deny, and do NOT push.
    //  4. Otherwise push(now) and Allow. Only allowed requests are recorded.
    (void)req;
    (void)max_;
    (void)window_;
    (void)clock_;
    return Decision::deny("not implemented", name());
}

std::size_t RateLimitPolicy::tracked() const noexcept { return times_.size(); }
