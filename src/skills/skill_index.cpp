// src/skills/skill_index.cpp — YOU IMPLEMENT. Spec §6.3.

#include "skills/skill_index.h"
#include "util/min_heap.h"
#include "util/text.h"

/**
 * Function: add()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: adds the doc id to the list of each word in its text,
 *              only once even if a word repeats
 */
void SkillIndex::add(std::size_t doc_id, std::string_view text) {
    std::vector<std::string> words = unique_tokens(text);       // each word only once
    // add doc_id to each word's list
    for (std::size_t i = 0; i < words.size(); i++) {
        // word is new, so start it w/ an empty list
        if (postings_.find(words[i]) == postings_.end()) {
            postings_[words[i]] = std::vector<std::size_t>();
        }
        postings_[words[i]].push_back(doc_id);
    }
}

/**
 * Function: postings()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: returns the list of document ids that have a word,
 *              or nullptr if no document has it
 */
const std::vector<std::size_t>* SkillIndex::postings(std::string_view word) const {
    auto it = postings_.find(std::string(word));        // the map's keys are strings, so word is converted
    // the word was found in the index
    if (it != postings_.end()) {
        return &it->second;                             // address of the list inside the map
    }
    // no document has the word
    else {
        return nullptr;
    }
}

/**
 * Function: word_count()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: returns how many different words have been added
 */
std::size_t SkillIndex::word_count() const noexcept {
    return postings_.size();
}

std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    // TODO: score documents using only the posting lists of the query's
    // words, then rank with top_k().
    // Clues:
    //  * Count with  std::unordered_map<std::size_t, std::size_t> score;
    //    walking the posting list of each word of unique_tokens(query)
    //    (a repeated query word counts once).
    //  * Put (score, doc_id) pairs in a vector and call top_k with a
    //    comparator meaning "a is WORSE than b": lower score is worse; with
    //    equal scores the LARGER doc_id is worse.
    //  * Don't copy the lambda in skill_index_linear.cpp: that one is a
    //    std::sort order ("a comes first"), the opposite direction.
    (void)query;
    (void)k;
    return {};
}
