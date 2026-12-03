# Final Project Design Log
**Author:** <your name> · **P2 code used:** <my own | instructor reference> · **P3 code used:** <my own | instructor reference>
**Tools used:** <AI assistants / other tools, and what you used them for>

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)
<!-- List every pointer change in (a) a get() hit on a middle node and
     (b) a put() that evicts. Then argue O(1). -->
### a get() hit on a middle node
```
1 - node->prev->next = node->next
2 - node->next->prev = node->prev
3 - node->next       = head
4 - head->prev       = node
5 - head             = node
6 - node->prev       = nullptr
```
6 pointer changes

### a put() that evicts
```
1 - tail->prev->next = nullptr
2 - tail             = tail->prev
    map erase old tail's key; delete old tail
3 - newNode->next    = head
4 - head->prev       = newNode
5 - head             = newNode
6 - newNode->prev    = nullptr
    newNode added to map
```
6 pointer changes

### why  it's O(1)
get and put uses map_ hash table (finds, inserts, erases), which takes 
on average O(1) time. this is faster than traditional array look up, iterating
through the array, which can take up to O(N) time. with that in mind, the list
would update on average O(1) time as it uses the map_ hash table as well to spot
an existing node, and then carry on a fixed amount of pointer changes that don't
change with different sized caches.


## 2. Heap and top_k
<!-- Why is top_k O(n log k)? One measurement against a full sort. -->
heap_topKTimings: 100k random numbers tested at run time with k = 10
top_k() = 0.138 ms
std::sort() = 8.087 ms

## 3. BST height
<!-- Your printed heights for ids 1..1000 inserted in order vs. shuffled.
     Why do sequential ids degenerate the tree, what does it do to find(),
     and what would fix it? -->
sorted ids height: 1000
random ids height: 23

## 4. Three colors in DFS
<!-- Why gray and black must be different. Give a small graph where a
     visited/not-visited DFS would report a cycle that is not there. -->

## 5. Inverted index vs. linear scan
<!-- Your timing table at 100 / 1,000 / 5,000 documents, and what the trend
     shows. -->

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | | |
| 1,000 | | |
| 5,000 | | |

## 6. Threat model
<!-- 3–5 sentences: what does the default policy chain defend against, and
     what does it NOT? (Hint: python3 is on the allowlist.) -->

## 7. What I would design differently
### policychain::evaluate
  when writing the test for nested chains (pol_nestedChain), i noticed
  the policy name check is redundant. it checks for it a chain returns its own deny
  "chain" but in my code for evaluate() it can't do that as it returns the child's decision
```
if (childDecision.kind == Decision::Kind::Deny) {
     return childDecision;
}
```
  i wouldn't change my code as i believe this is more accurate representation of what
  is actually blocking the command. i would instead design the test differently to not have that
  check and keep everything else to show that a deny from the inner chain can reach the caller