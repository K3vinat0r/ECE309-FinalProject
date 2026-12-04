// tests/final/test_final.cpp — YOUR TEST SUITE (spec §8).
//
// You need at least 20 tests. The 8 examples below are given and count:
//   Memory  (4): heap, lru, bst, ctx
//   Policy  (2): pol x2
//   Skills  (2): graph, index
// Write at least 12 more of your own, covering the list in spec §8.
// Name tests <area>_<what> with the areas heap, lru, bst, ctx, pol, graph,
// index, so the summary groups them.
//
//   ./build/test_final              run everything
//   ./build/test_final lru_         only tests whose names start with lru_
//   ./build/test_final =lru_evicts_least_recently_used    one test, exactly
//   ./build/test_final --list       list test names
//
// If a sanitizer error (ASan/UBSan) aborts the run, the tests after it do
// not run: rerun the failing test alone with =its_name and read the FIRST
// stack frame that is in your own file.
//
// CHECK_EQ(a, b) prints both values when it fails (vectors too), so prefer
// it over CHECK(a == b).
//
// Helpers you can use (tests/test_helpers.h): TempDir, write_text,
// write_skill, FixedPolicy, ScriptedConfirmer, LinesInput, StringOutput,
// parse_ok, args1. ManualClock is in policy/policy.h.

#include "../mini_test.h"
#include "../test_helpers.h"

#include "memory/context_builder.h"
#include "memory/memory_index.h"
#include "memory/memory_store.h"
#include "policy/policies.h"
#include "policy/policy_chain.h"
#include "skills/dep_graph.h"
#include "skills/skill_catalog.h"
#include "skills/skill_index.h"
#include "util/lru_cache.h"
#include "util/min_heap.h"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <cstdlib>      // rand
#include <algorithm>    // std::sort, std::reverse
#include <chrono>       // std::chrono::steady_clock, std::chrono::duration

// =========================================================================
// Memory — 4 examples
// =========================================================================

// Example 1 (heap): items come back smallest first, duplicates included.
TEST(heap_pops_in_order) {
    MinHeap<int> h;
    for (int x : {5, 1, 4, 1, 3}) h.push(x);
    CHECK_EQ(h.size(), std::size_t{5});
    CHECK_EQ(h.top(), 1);
    std::vector<int> got;
    while (!h.empty()) got.push_back(h.pop());
    CHECK_EQ(got, (std::vector<int>{1, 1, 3, 4, 5}));
}

// Example 2 (lru): the least recently USED entry is evicted, and get()
// counts as a use.
TEST(lru_evicts_least_recently_used) {
    LruCache<std::string, int> c(2);
    c.put("a", 1);
    c.put("b", 2);
    REQUIRE(c.get("a") != nullptr);   // "a" is now the most recent
    c.put("c", 3);                    // full: "b" must go
    CHECK(c.contains("a"));
    CHECK(!c.contains("b"));
    CHECK_EQ(c.keys_mru_to_lru(), (std::vector<std::string>{"c", "a"}));
    CHECK_EQ(c.stats().evictions, std::size_t{1});
}

// Example 3 (bst): removing a node with two children keeps the tree sorted,
// keeps every other record, and lowers size() by exactly one.
TEST(bst_remove_two_children) {
    MemoryIndex t;
    for (std::uint64_t id : {50, 30, 70, 60, 80}) REQUIRE(t.insert(MemoryRecord{id, "m" + std::to_string(id)}));
    REQUIRE(t.remove(70));
    std::vector<std::uint64_t> ids;
    t.for_each_in_order([&](const MemoryRecord& r) { ids.push_back(r.id); });
    CHECK_EQ(ids, (std::vector<std::uint64_t>{30, 50, 60, 80}));
    CHECK(t.find(70) == nullptr);
    REQUIRE(t.find(80) != nullptr);
    CHECK_EQ(t.find(80)->text, std::string("m80"));
    CHECK_EQ(t.size(), std::size_t{4});
}

// Example 4 (ctx): the worked example in spec §4.4.
TEST(ctx_spec_example) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 3rd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, false},       // 5  dropped 2nd
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected
    ContextPlan p = select_context(items, 50, 2);
    CHECK_EQ(p.keep, (std::vector<std::size_t>{0, 1, 4, 6, 7}));
    CHECK_EQ(p.total_tokens, std::size_t{50});
    CHECK(!p.over_budget);
}

// =========================================================================
// Policy — 2 examples
// =========================================================================

// Example 5 (pol): the sliding window. A request exactly `window` seconds
// after an allowed one no longer counts it.
TEST(pol_rate_limit_window_boundary) {
    ManualClock clock(100);
    RateLimitPolicy p(2, 10.0, clock);   // at most 2 per 10 s
    CommandRequest req;
    req.program = "ls";
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 100
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 101
    clock.advance(1);
    CHECK(p.evaluate(req).kind == Decision::Kind::Deny);    // t = 102: two in the window
    clock.advance(8);
    CHECK(p.evaluate(req).kind == Decision::Kind::Allow);   // t = 110: 100 has left (110 - 100 = 10)
    CHECK(p.tracked() <= 2u);
}

// Example 6 (pol): first Deny wins and later policies are not asked; with no
// Deny, the FIRST Ask is returned unchanged.
TEST(pol_chain_first_deny_stops_first_ask_wins) {
    auto ask1 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask1");
    auto ask2 = std::make_unique<FixedPolicy>(Decision::Kind::Ask, "ask2");
    PolicyChain chain;
    REQUIRE(chain.add(std::make_unique<FixedPolicy>(Decision::Kind::Allow, "ok")));
    REQUIRE(chain.add(std::move(ask1)));
    REQUIRE(chain.add(std::move(ask2)));
    CommandRequest req;
    req.program = "git";
    Decision d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Ask);
    CHECK_EQ(d.policy, std::string("ask1"));

    auto deny = std::make_unique<FixedPolicy>(Decision::Kind::Deny, "no");
    auto after = std::make_unique<FixedPolicy>(Decision::Kind::Allow, "after");
    FixedPolicy* after_ptr = after.get();   // still valid: the chain owns it now
    REQUIRE(chain.add(std::move(deny)));
    REQUIRE(chain.add(std::move(after)));
    d = chain.evaluate(req);
    CHECK(d.kind == Decision::Kind::Deny);
    CHECK_EQ(d.policy, std::string("no"));
    CHECK_EQ(after_ptr->calls, 0);     // never evaluated: the chain stopped at the Deny
}

// =========================================================================
// Skills — 2 examples
// =========================================================================

// Example 7 (graph): post-order load order, and a cycle message that lists
// only the nodes still on the DFS path (b is already finished).
TEST(graph_order_and_cycle_message) {
    DepGraph g;
    for (const char* n : {"a", "b", "c", "d"}) g.add_node(n);
    g.add_edge("a", "b");   // a requires b
    g.add_edge("a", "c");
    g.add_edge("b", "d");
    g.add_edge("c", "d");   // diamond: d is reached twice, but it is not a cycle
    std::vector<std::string> order;
    std::string error;
    REQUIRE(g.order_from("a", &order, &error));
    CHECK_EQ(order, (std::vector<std::string>{"d", "b", "c", "a"}));

    g.add_edge("c", "a");   // now a -> c -> a is a cycle
    CHECK(!g.order_from("a", &order, &error));
    CHECK_EQ(error, std::string("cycle: a -> c -> a"));
}

// Example 8 (index): rank by number of distinct query words; ties go to the
// smaller doc id.
TEST(index_ranking_and_ties) {
    SkillIndex ix;
    ix.add(0, "format numbers");
    ix.add(1, "csv report with table and numbers");
    ix.add(2, "table format");
    ix.add(3, "unrelated");
    CHECK_EQ(ix.search("csv table numbers", 10), (std::vector<std::size_t>{1, 0, 2}));
    CHECK_EQ(ix.search("format table", 1), (std::vector<std::size_t>{2}));
    REQUIRE(ix.postings("numbers") != nullptr);
    CHECK_EQ(*ix.postings("numbers"), (std::vector<std::size_t>{0, 1}));
}

// =========================================================================
// Your tests (at least 12 more). Spec §8 lists what they must cover.
// =========================================================================

/**
 * File Tested: min_heap.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: test if an empty heap throws an exception
 */
TEST(heap_throwsIfEmpty) {
    MinHeap<int> emptyHeap;
    CHECK_THROWS(emptyHeap.top(), std::out_of_range);
    CHECK_THROWS(emptyHeap.pop(), std::out_of_range);
}

/**
 * File Tested: min_heap.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: test if function top_k() works with different k values and random numbers
 */
TEST(heap_topKWorks) {
    std::vector<int> list = {1, -1, 0};
    CHECK_EQ(top_k(list, 1), (std::vector<int>{1}));        // k < list
    CHECK_EQ(top_k(list, 5), (std::vector<int>{1, 0, -1})); // k > list
    CHECK_EQ(top_k(list, 0), (std::vector<int>{}));         // k = 0

    // write 100 random numbers (index 0 - 99)
    std::vector<int> randomNumbers;
    for (int i = 0; i < 100; i++) {
        randomNumbers.push_back(rand());
    }

    std::vector<int> sortedNumbers = randomNumbers;             // copy of randomNumbers but sorted
    std::sort(sortedNumbers.begin(), sortedNumbers.end());      // smallest -> largest
    std::reverse(sortedNumbers.begin(), sortedNumbers.end());   // largest -> smallest

    sortedNumbers.resize(10);                   // size array to first ten
    randomNumbers = top_k(randomNumbers, 10);   // take top ten with top_k

    CHECK_EQ(randomNumbers, sortedNumbers);
}

/**
 * File Tested: min_heap.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: prints the time of top_k() vs std::sort
 */
TEST (heap_topKTimings) {
    // write 100k random numbers
    std::vector<int> largeList;
    for (int i = 0; i < 100000; i++) {
        largeList.push_back(rand());
    }
    std::vector<int> largeList2 = largeList;                // copy for top_k

    auto startTime = std::chrono::steady_clock::now();      // start time
    std::sort(largeList.begin(), largeList.end());
    auto sortEndTime = std::chrono::steady_clock::now();    // sortEndTime - startTime = time elapsed for sort()
    top_k(largeList2, 10);
    auto topKEndTime = std::chrono::steady_clock::now();    // topKEndTime - sortEndTime = time elapsed for top_k()

    // milliseconds each one took
    std::chrono::duration<double, std::milli> sortTime = sortEndTime - startTime;
    std::chrono::duration<double, std::milli> topKTime = topKEndTime - sortEndTime;
    std::printf("top_k():     %.3f ms\n", topKTime.count());
    std::printf("std::sort(): %.3f ms\n", sortTime.count());
}

/**
 * File Tested: lru_cache.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: test if putting a key that already exists
 *              would update its value without evicting it
 */
TEST (lru_putExistingKey) {
    // create full cache w/ size 5
    LruCache<std::string, int> cache(5);
    cache.put("K", 1), cache.put("E", 2), cache.put("V", 3),
    cache.put("I", 4), cache.put("N", 5);

    cache.put("K", 11);                                                     // put "K" w/ new value
    std::vector<std::string> keys = cache.keys_mru_to_lru();                // keys from head to tail

    CHECK_EQ(keys, (std::vector<std::string>{"K", "N", "I", "V", "E"}));    // "K" now most recently used
    CHECK_EQ(*cache.get("K"), 11);                                          // check if "K" holds new value
    CHECK_EQ(cache.stats().evictions, std::size_t{0});                      // nothing removed
}

/**
 * File Tested: lru_cache.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: test if caches with a capacity of 0 and 1
 *              will hold the right item
 */
TEST (lru_capacity) {
    LruCache<std::string, int> emptyCache(0);   // cache w/ capacity of 0
    emptyCache.put("K", 1);
    CHECK(emptyCache.size() == 0);              // check size haven't changed
    CHECK(!emptyCache.contains("K"));           // check empty cache doesn't hold anything

    LruCache<std::string, int> singleCache(1);  // cache w/ capacity of 1
    singleCache.put("A", 1);
    singleCache.put("R", 2);
    CHECK(singleCache.size() == 1);             // check size haven't changed
    CHECK(singleCache.contains("R")             // check cache holds most recently used item
      && !singleCache.contains("A"));           // and removed least recently used item
}

/**
 * File Tested: lru_cache.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 27, 2026
 * Description: test if hits, misses, and evictions are counted properly
 */
TEST (lru_countsHitsAndMisses) {
    LruCache<std::string, int> cache(4);
    cache.put("U", 7), cache.put("S", 8), cache.put("C", 8), cache.put("N", 1);

    cache.get("S");                                         // hit - "S" is cached
    CHECK_EQ(cache.stats().hits, std::size_t{1});

    cache.get("D");                                         // miss - "D" isn't cached
    CHECK_EQ(cache.stats().misses, std::size_t{1});

    cache.put("A", 1);                                      // eviction - "A" is entered and "U" is evicted
    CHECK_EQ(cache.stats().evictions, std::size_t{1});
}

/**
 * File Tested: lru_cache.h
 * 
 * Author: Kevin Aroche Rios
 * Date: November 28, 2026
 * Description: test if erasing nodes from the head, middle, tail would still be in the right order
 */
TEST (lru_eraseHeadMiddleTail) {
    LruCache<std::string, int> cache(7);                                                            // cache "RALEIGH"
    cache.put("H", 6), cache.put("G", 5), cache.put("I", 4), cache.put("E", 3),
    cache.put("L", 2), cache.put("A", 1), cache.put("R", 0);

    cache.erase("R");                                                                               // erase head
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"A", "L", "E", "I", "G", "H"}));

    cache.erase("H");                                                                               // erase tail
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"A", "L", "E", "I", "G"}));

    cache.erase("E");                                                                               // erase middle
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"A", "L", "I", "G"}));

    cache.erase("I");                                                                               // erase random node
    CHECK_EQ(cache.keys_mru_to_lru(), (std::vector<std::string>{"A", "L", "G"}));
}

/**
 * File Tested: memory_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: test if remove() removes a leaf, a node w/ 1 child
 *              and a node w/ 2 children properly
 */
TEST(bst_removeAllCases) {
    MemoryIndex tree;

    // binary tree
    tree.insert(MemoryRecord{9, "a"});
    tree.insert(MemoryRecord{5, "b"});
    tree.insert(MemoryRecord{15, "c"});
    tree.insert(MemoryRecord{1, "d"});
    tree.insert(MemoryRecord{7, "e"});

    CHECK(tree.remove(7));  // removes leaf
    CHECK(tree.remove(5));  // removes node w/ 1 child
    CHECK(tree.remove(9));  // removes node w/ 2 children

    CHECK(tree.find(7) == nullptr);     // removed
    CHECK(tree.find(5) == nullptr);
    CHECK(tree.find(9) == nullptr);
    CHECK(tree.find(1) != nullptr);     // remaining
    CHECK(tree.find(15) != nullptr);
}

/**
 * File Tested: memory_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: checks the height of the binaru tree
 */
TEST (bst_heightOfTree) {
    MemoryIndex tree;

    // binary tree
    tree.insert(MemoryRecord{9, "a"});
    tree.insert(MemoryRecord{5, "b"});
    tree.insert(MemoryRecord{15, "c"});
    tree.insert(MemoryRecord{1, "d"});
    tree.insert(MemoryRecord{7, "e"});

    CHECK_EQ(tree.height(), std::size_t{3});    // height is 3
}

/**
 * File Tested: memory_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: checks for duplicate nodes in the binaru tree
 */
TEST (bst_rejectDuplicate) {
    MemoryIndex tree;

    // binary tree
    tree.insert(MemoryRecord{9, "a"});
    tree.insert(MemoryRecord{5, "b"});
    tree.insert(MemoryRecord{15, "c"});
    tree.insert(MemoryRecord{1, "d"});
    tree.insert(MemoryRecord{7, "e"});

    MemoryRecord duplicate{9, "f"};                     // duplicate

    CHECK(!tree.insert(duplicate));                     // reject insert
    CHECK_EQ(tree.find(9)->text, std::string("a"));     // text is untouched
    CHECK_EQ(tree.size(), std::size_t{5});              // size is untouched
}

/**
 * File Tested: memory_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: check to see if binary tree is visited from
 *              smallest to largest node
 */
TEST (bst_sortInOrder) {
    MemoryIndex tree;

    // binary tree
    tree.insert(MemoryRecord{9, "a"});
    tree.insert(MemoryRecord{5, "b"});
    tree.insert(MemoryRecord{15, "c"});
    tree.insert(MemoryRecord{1, "d"});
    tree.insert(MemoryRecord{7, "e"});

    std::vector<std::uint64_t> sortedIDs;                               // holds nodes sorted in order

    // adds a node's id to the list
    auto storeID = [&sortedIDs](const MemoryRecord& rec) {
        sortedIDs.push_back(rec.id);
    };

    // run storeID on every node from smallest to largest
    tree.for_each_in_order(storeID);

    CHECK_EQ(sortedIDs, (std::vector<std::uint64_t>{1, 5, 7, 9, 15}));  // nodes are visited in order
}

/**
 * File Tested: memory_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: November 29, 2026
 * Description: prints height of trees with sorted nodes
 *              and scrambled/random nodes
 */
TEST (bst_printTreesHeight) {
    MemoryIndex sortedTree;
    MemoryIndex randomTree;

    // sorted tree w/ height 1000
    for (std::uint64_t id = 1; id <= 1000; id++) {
        sortedTree.insert(MemoryRecord{id, "a"});
    }
    // random tree w/ same 1000 ids but in random order
    while (randomTree.size() < 1000) {
        std::uint64_t id = std::rand() % 1000 + 1;
        randomTree.insert(MemoryRecord{id, "a"});
    }

    std::printf("sorted ids height: %zu\n", sortedTree.height());
    std::printf("random ids height: %zu\n", randomTree.height());
}

/**
 * File Tested: context_builder.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 1, 2026
 * Description: checks pinned item survives
 */
TEST (ctx_pinnedItemsSurvives) {
    // from example
    std::vector<ContextItem> items{
        {Role::System, 10, false},     // 0  protected
        {Role::User, 10, false},       // 1
        {Role::Assistant, 10, false},  // 2  dropped 2nd (oldest assistant)
        {Role::Tool, 10, false},       // 3  dropped 1st
        {Role::Assistant, 10, false},  // 4
        {Role::Tool, 10, true},        // 5  pinned
        {Role::User, 10, false},       // 6  recent: protected
        {Role::Assistant, 10, false}}; // 7  recent: protected

    ContextPlan plan = select_context(items, 60, 2);                    // keep last 2 (6 & 7), budget is 60 tokens

    CHECK_EQ(plan.keep, (std::vector<std::size_t>{0, 1, 4, 5, 6, 7}));  // check pinned item make the kept list
    CHECK(!plan.over_budget);                                           // still in budget
}

/**
 * File Tested: context_builder.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 1, 2026
 * Description: checks that over budget works
 */
TEST (ctx_overBudget) {
    std::vector<ContextItem> items{
        {Role::System, 10, false},      // 0  protected
        {Role::User, 10, false},        // 1  dropped
        {Role::Assistant, 10, false},   // 2  dropped
        {Role::Tool, 10, false},        // 3  dropped
        {Role::Assistant, 10, false},   // 4  dropped
        {Role::Tool, 10, false},        // 5  dropped
        {Role::User, 10, false},        // 6  recent: protected
        {Role::Assistant, 10, false}};  // 7  recent: protected

    ContextPlan plan = select_context(items, 20, 2);            // low token budget (20 tokens)

    CHECK_EQ(plan.keep, (std::vector<std::size_t>{0, 6, 7}));   // 0, 6 & 7 protected
    CHECK_EQ(plan.total_tokens, std::size_t{30});               // total token count: 30
    CHECK(plan.over_budget);                                    // 30 > 20, so it's over budget
}

/**
 * File Tested: policies.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: tests all policies (allowlist, argumentpattern, confirmpolicy)
 *              with allow, deny, and ask cases
 */
TEST (pol_allPolicies) {
    AllowlistPolicy list({"ls", "git", "echo"});        // list of allowed commands

    CommandRequest allow;                               // command that is in the list
    allow.program = "git";
    CHECK(list.evaluate(allow).kind == Decision::Kind::Allow);
    CommandRequest deny;                                // command that is not in the list
    deny.program = "rm";
    CHECK(list.evaluate(deny).kind == Decision::Kind::Deny);

    ArgumentPatternPolicy patterns({";", "rm -rf"});    // list of blocked patterns

    CommandRequest allow2;                              // command is not blocked
    allow2.program = "cat";
    allow2.args = {"a"};
    CHECK(patterns.evaluate(allow2).kind == Decision::Kind::Allow);
    CommandRequest deny2;                               // command is blocked
    deny2.program = "rm";
    deny2.args = {"-rf"};
    CHECK(patterns.evaluate(deny2).kind == Decision::Kind::Deny);

    ConfirmPolicy confirm({"ls", "git", "make"});       // list of programs that need confirmation

    CommandRequest ask;                                 // program needs confirmation
    ask.program = "git";
    CHECK(confirm.evaluate(ask).kind == Decision::Kind::Ask);
    CommandRequest allow3;                              // program doesn't need confirmation
    allow3.program = "echo";
    CHECK(confirm.evaluate(allow3).kind == Decision::Kind::Allow);
}

/**
 * File Tested: policy_chain.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 2, 2026
 * Description: checks that a deny from a chain inside another chain
 *              keeps the name of the policy that denied it
 */
TEST (pol_nestedChain) {
    std::vector<std::string> allowedPrograms = {"ls"};      // list of allowed programs for policy chain
    std::vector<std::string> blockedPatterns = {";"};       // list of blocked patterns

    // inner chain - points to a chain containing the list of allowed programs
    auto inner = std::make_unique<PolicyChain>();
    REQUIRE(inner->add(std::make_unique<AllowlistPolicy>(allowedPrograms)));

    // outer chain - holds the list of blocked patterns, and then nests the list of allowed
    //               programs pointed by the inner chain
    PolicyChain outer;
    REQUIRE(outer.add(std::make_unique<ArgumentPatternPolicy>(blockedPatterns)));
    REQUIRE(outer.add(std::move(inner)));

    CommandRequest blockedRequest;                          // holds a command not in list of allowed programs
    blockedRequest.program = "git";

    Decision result = outer.evaluate(blockedRequest);       // ask from policy chain (outer chain), then the list of allowed programs (inner chain)
    CHECK(result.kind == Decision::Kind::Deny);             // result is denied
    CHECK_EQ(result.policy, std::string("allowlist"));      // the denial came from the allowlist policy in the inner chain
}

/**
 * File Tested: dep_graph.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: checks a chain loads in order, and starting in the middle
 *              leaves out the skills above it
 */
TEST (graph_chainOrder) {
    DepGraph graph;
    for (const char* n : {"a", "b", "c", "d"}) graph.add_node(n);   // d is not connected to anything
    graph.add_edge("a", "b");                                       // a requires b
    graph.add_edge("b", "c");                                       // b requires c

    std::vector<std::string> fromA;                                 // load order starting at a
    std::vector<std::string> fromB;                                 // load order starting at b
    std::string error;

    // both orders are found without an error
    REQUIRE(graph.order_from("a", &fromA, &error));
    REQUIRE(graph.order_from("b", &fromB, &error));

    // each skill comes after its requirements, and d is left out of both
    CHECK_EQ(fromA, (std::vector<std::string>{"c", "b", "a"}));
    CHECK_EQ(fromB, (std::vector<std::string>{"c", "b"}));          // a is left out since b doesn't need it
}

/**
 * File Tested: dep_graph.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: test the cycle message when a node requires itself
 *              and when 3 nodes loop back to a
 */
TEST (graph_cycleMessages) {
    // a needs a
    DepGraph selfLoop;
    selfLoop.add_node("a");
    selfLoop.add_edge("a", "a");

    // a -> b -> c -> a
    DepGraph bigLoop;
    bigLoop.add_node("a");
    bigLoop.add_node("b");
    bigLoop.add_node("c");
    bigLoop.add_edge("a", "b");
    bigLoop.add_edge("b", "c");
    bigLoop.add_edge("c", "a");

    std::vector<std::string> order;
    std::string selfError;
    std::string bigError;
    bool selfOk = selfLoop.order_from("a", &order, &selfError);
    bool bigOk = bigLoop.order_from("a", &order, &bigError);        // message starts at whatever node we start from

    // both should fail w/ a cycle
    CHECK(!selfOk);
    CHECK_EQ(selfError, std::string("cycle: a -> a"));              // path is only a, then a again
    CHECK(!bigOk);
    CHECK_EQ(bigError, std::string("cycle: a -> b -> c -> a"));     // path from a, then a again
}

/**
 * File Tested: dep_graph.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: test the exact message when a skill requires one that doesn't
 *              exist, and when the starting skill isn't in the graph
 */
TEST (graph_missingRequirement) {
    // a -> b -> ghost (never added)
    DepGraph graph;
    graph.add_node("a");
    graph.add_node("b");
    graph.add_edge("a", "b");
    graph.add_edge("b", "ghost");

    std::vector<std::string> order;
    std::string error;
    bool ok = graph.order_from("a", &order, &error);
    CHECK(ok == false);                                         // a missing skill means no load order
    CHECK(error == "missing: ghost (required by b)");           // b asked for it, not a

    bool ok2 = graph.order_from("zzz", &order, &error);         // zzz is not in the graph
    CHECK(!ok2);
    CHECK_EQ(error, std::string("unknown: zzz"));
}

/**
 * File Tested: dep_graph.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: test that dependents are sorted by distance, and then by name
 */
TEST (graph_dependentsOrder) {
    DepGraph graph;
    graph.add_node("a");
    graph.add_node("b");
    graph.add_node("c");
    graph.add_node("d");
    graph.add_node("e");
    graph.add_node("f");
    graph.add_edge("b", "a");
    graph.add_edge("c", "a");
    graph.add_edge("f", "b");                                   // without the sort f would come before d and e
    graph.add_edge("d", "c");
    graph.add_edge("e", "c");

    std::vector<std::string> result = graph.dependents("a");    // everything that needs a
    REQUIRE(result.size() == 5);                                // b, c, d, e, f
    CHECK(result[0] == "b");
    CHECK(result[1] == "c");
    CHECK(result[2] == "d");
    CHECK(result[3] == "e");
    CHECK(result[4] == "f");
}

/**
 * File Tested: skill_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: test that a repeated word only lists its doc once,
 *              and that searches that can't match return nothing
 */
TEST (index_postingsOncePerDoc) {
    SkillIndex ix;
    ix.add(0, "red red red blue");
    ix.add(1, "blue green");

    // red is in doc 0 three times but only listed once
    REQUIRE(ix.postings("red") != nullptr);
    CHECK_EQ(*ix.postings("red"), (std::vector<std::size_t>{0}));

    // blue is in both docs
    REQUIRE(ix.postings("blue") != nullptr);
    CHECK_EQ(*ix.postings("blue"), (std::vector<std::size_t>{0, 1}));

    // nothing should match
    CHECK(ix.postings("missing") == nullptr);
    CHECK(ix.search("", 5).empty());                // empty query
    CHECK(ix.search("missing", 5).empty());         // no indexed word
    CHECK(ix.search("red", 0).empty());             // k is 0
}

/**
 * File Tested: skill_index.cpp
 * 
 * Author: Kevin Aroche Rios
 * Date: December 3, 2026
 * Description: prints how long a search takes with the index and with a linear scan
 *              for 100, 1000, and 5000 documents, and checks both give the same results
 */
TEST (index_timings) {
    int sizes[] = {100, 1000, 5000};                    // how many documents to try
    std::vector<std::string> queries;
    queries.push_back("w1 w2");
    queries.push_back("w10 w20");
    queries.push_back("w30 w40");
    queries.push_back("w50 w60");

    // try each number of documents
    for (int size : sizes) {
        std::vector<std::string> docs;
        SkillIndex ix;

        // make the documents out of 8 random words each
        for (int i = 0; i < size; i++) {
            std::string text = "";
            // add the 8 random words to this document
            for (int j = 0; j < 8; j++) {
                int word = std::rand() % 200;
                text = text + "w" + std::to_string(word) + " ";
            }
            docs.push_back(text);
            ix.add(i, text);
        }

        auto start1 = std::chrono::steady_clock::now();
        // search with the index, every query, 50 times
        for (int r = 0; r < 50; r++) {
            for (std::size_t q = 0; q < queries.size(); q++) {
                std::vector<std::size_t> result = ix.search(queries[q], 5);
                (void)result;
            }
        }
        auto end1 = std::chrono::steady_clock::now();

        auto start2 = std::chrono::steady_clock::now();
        // search with the linear scan, every query, 50 times
        for (int r = 0; r < 50; r++) {
            for (std::size_t q = 0; q < queries.size(); q++) {
                std::vector<std::size_t> result = linear_search(docs, queries[q], 5);
                (void)result;
            }
        }
        auto end2 = std::chrono::steady_clock::now();

        // 200 is 50 rounds times 4 queries
        double indexMs = std::chrono::duration<double, std::milli>(end1 - start1).count() / 200;
        double linearMs = std::chrono::duration<double, std::milli>(end2 - start2).count() / 200;
        std::printf("%d docs: index %f ms, linear %f ms per query\n", size, indexMs, linearMs);

        // both ways should give the same results for every query
        for (std::size_t q = 0; q < queries.size(); q++) {
            CHECK_EQ(ix.search(queries[q], 5), linear_search(docs, queries[q], 5));
        }
    }
}

int main(int argc, char** argv) { return mt::run_all(argc, argv); }
