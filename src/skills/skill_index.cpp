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

/**
 * Function: search()
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: finds up to k documents that have the query's words,
 *              most matching words first, and the smaller doc id first on a tie
 */
std::vector<std::size_t> SkillIndex::search(std::string_view query, std::size_t k) const {
    std::vector<std::string> words = unique_tokens(query);          // each query word only once
    std::unordered_map<std::size_t, std::size_t> score;             // doc id -> how many query words it has

    // go through each query word
    for (std::size_t i = 0; i < words.size(); i++) {
        const std::vector<std::size_t>* list = postings(words[i]);  // docs that have this word
        // only words in the index have a list
        if (list != nullptr) {
            // each doc in the list gets 1 more point
            for (std::size_t j = 0; j < list->size(); j++) {
                score[(*list)[j]] += 1;
            }
        }
    }

    std::vector<std::pair<std::size_t, std::size_t>> items;         // (score, doc id)
    // flip to (score, id) so top_k can rank them
    for (auto it = score.begin(); it != score.end(); ++it) {
        items.push_back(std::pair<std::size_t, std::size_t>(it->second, it->first));
    }

    // a is worse than b if it has a lower score, or the same score and a larger doc id
    auto worse = [](const std::pair<std::size_t, std::size_t>& a,
                    const std::pair<std::size_t, std::size_t>& b) {
        return a.first < b.first || (a.first == b.first && a.second > b.second);
    };
    std::vector<std::pair<std::size_t, std::size_t>> best = top_k(items, k, worse);

    std::vector<std::size_t> result;
    // keep the doc ids
    for (std::size_t i = 0; i < best.size(); i++) {
        result.push_back(best[i].second);
    }
    return result;
}
