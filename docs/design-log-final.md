# Final Project Design Log
**Author:** Kevin Aroche Rios · **P2 code used:** My own · **P3 code used:** My own
**Tools used:** Claude: explained the different decisions of the four policies and how they behave together

<!-- 700–1,000 words. An argument, not a diary: say what you decided, what
     you rejected, and what evidence backs it up. Paste the numbers your
     tests print. Delete these comments before submitting. -->

## 1. LRU cache: why get and put are O(1)

### A get() hit on a middle node
```
1 - node->prev->next = node->next
2 - node->next->prev = node->prev
3 - node->next       = head
4 - head->prev       = node
5 - head             = node
6 - node->prev       = nullptr
```
6 pointer changes

### A put() that evicts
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

### Why  it's O(1)
Get and put use map_ hash table (finds, inserts, erases), which takes 
on average O(1) time. This is faster than traditional array look up, iterating
through the array, which can take up to O(N) time. The list would update on average O(1)
time as it uses the map_ hash table as well to spot an existing node, and then carry on a
fixed amount of pointer changes that don't change with different sized caches.

## 2. Heap and top_k

```
heap_topKTimings (release build, sanitizers off): 100k random numbers with k = 10
top_k() = 0.086 ms
std::sort() = 4.103 ms
```
top_k only keeps a heap of the k best items so far, with the smallest of them on top. Each of the n items gets compared with the top, and if it's bigger it replaces it, which costs about log k. So the whole thing is about n * log k. Sorting everything is n * log n, and since k = 10 is way smaller than n = 100,000, top_k ended up about 48 times faster. The gap is bigger than n log n vs n log k alone would say, since most of the numbers are smaller than the top and get skipped after one compare, while sort has to move every number.

## 3. BST height

```
Sorted ids (1 to 1000 in order): height 1000
Shuffled ids (1 to 1000 in random order): height 23
```
When the ids come in order, every new id is bigger than everything in the tree, so it just goes to the right of the last node. Nothing ever goes left, so the tree ends up as a linked list and the height is n. That makes find() slow, because it has to go through the nodes one by one, up to 1000 steps here, instead of about log n. The shuffled tree is only 23 tall, so find takes at most 23 steps. The fix would be to balance the tree with AVL. It rotates after each insert and remove so the tree stays about log n tall, even if the ids come in order.

## 4. Three colors in DFS

Graph: A requires B and C, B requires D, C requires D. No cycle, it's just a diamond where D is reached two ways.

Two colors:
1. A -> B -> D, D gets marked visited
2. Go back up to A, then A -> C -> D
3. D is already visited, so it says there's a cycle. But D was already finished, it's not on the current path

Three colors, where white is not seen, gray is on the path, and black is finished:
1. A -> B -> D, D is gray while it's being checked and turns black once it's done
2. Then A -> C -> D, but D is already black so it just gets skipped, so there's no cycle

A real cycle only happens if you hit a gray node. Like if C also required A, then A -> C -> A would reach a while it's still gray.

## 5. Inverted index vs. linear scan

| documents | index (ms/query) | linear (ms/query) |
|---|---|---|
| 100 | 0.000409 | 0.053272 |
| 1,000 | 0.002775 | 0.610517 |
| 5,000 | 0.013873 | 2.972602 |

The linear scan gets slower about as fast as the documents grow. 100 to 5,000 documents is 50 times more, and it went from 0.053 ms to 2.97 ms, about 56 times slower. The index got slower too, about 34 times, since the test only uses 200 different words, so each word's list grows with the number of documents. But a query only looks at the lists for its own words instead of every document, so it's still about 130 times faster at 100 documents and around 200 times faster at 1,000 and 5,000. The gap levels off instead of growing, because both end up scaling with the number of documents, the index just touches way fewer of them.

## 6. Threat model

The chain blocks shell tricks like `;` and `|`, `rm -rf` and `sudo`, programs that aren't on the allowlist, and too many requests in a minute. What it can't stop is an allowed program doing something bad, like `python3 script.py` where script.py already has code that deletes files. The command itself has none of the blocked patterns, and the chain never looks inside the file. So for `git`, `make`, `g++` and `python3`, the confirm prompt is the only thing stopping misuse, and a user could just approve it without reading.

## 7. What I would design differently
### TEST (pol_nestedChain)
  When I was writing the test for nested chains, I noticedthe policy name check is redundant.
  It checks if a chain returns its own Deny "chain" but in my code for evaluate() it can't
  do that as it returns the child's decision:
```
if (childDecision.kind == Decision::Kind::Deny) {
     return childDecision;
}
```
  I wouldn't change my code as I believe this is more accurate representation of what
  is actually blocking the command. I would instead design the test differently to not have that
  check and keep everything else to show that a deny from the inner chain can reach the caller.
