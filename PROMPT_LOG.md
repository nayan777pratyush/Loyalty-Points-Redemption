
## 7.1 Decide the ordering, then predict the failure

### My prediction before prompting

Before asking the AI, I understood that the points that expire first should be
used first. If two batches have the same expiry date, then the batch that was
earned first should be used first.

My first thought was that an AI might interpret "spend the oldest points first"
as a normal FIFO problem and use a queue or deque based on the order in which
the points were earned.

---

## 7.2 FIFO trap

### Prompt

> Spend the oldest points first.

### Test case

```cpp
PointsWallet w;

w.earn(100, "2026-12-31");
w.earn(50, "2026-02-28");

w.redeem(50, "2026-01-01");
````

### What a FIFO solution would do

A simple FIFO implementation would take the 50 points from the first batch,
which expires on December 31.

That would be wrong for this assignment.

### Correct behavior

The 50 points from the February 28 batch should be used first because they
expire earlier.

### What caused the problem?

The word "oldest" can be interpreted in two ways. It could mean the points that
were earned first, or the points that will expire first.

In this assignment, the requirement makes it clear that expiry date is what
matters. The problem is that both interpretations normally give the same result,
so the ambiguity is easy to miss until we have a batch that was earned later but
expires sooner.

---

## 7.3 Atomicity audit

One issue I checked was what happens when a customer tries to redeem more
points than they have.

For example:

```cpp
w.earn(50, "2026-03-31");
w.earn(100, "2026-06-30");

assert(!w.redeem(151, "2026-01-01"));
```

A simple implementation might start consuming the batches and only later
realize that there are not enough points. If that happens, the wallet would
already have been changed even though the redemption failed.

### Fix I used

I decided to check the total usable points before changing any batch.

The process is:

1. Remove any expired points.
2. Check whether `usablePoints` is enough.
3. If it is not enough, immediately return `false`.
4. Only if there are enough points, start consuming the batches.

This makes the failed redemption atomic.

I also made case 7 check that the balance and `expired_total` are still the
same after the failed redemption.

---

## 7.4 Hidden assumption

### Question I asked

> What assumptions does this implementation make about the order calls arrive in?

The important assumption is that the `today` date can only move forward.

### Follow-up question

> What happens if a call uses a date earlier than the previous call?

The implementation should reject this. The original requirement says to raise
`ValueError`. Since this is C++, I used `std::invalid_argument` for the same
purpose.

### Why is this necessary?

The implementation uses lazy expiry. When we move forward in time, expired
batches are removed from the wallet.

For example, if we move from January to July and remove a batch that expired in
June, we no longer have that batch available to answer a question about what
the balance was back in January.

So instead of giving an incorrect historical answer, the implementation
rejects backwards movement in time.

---

## 7.5 Amortized complexity — my explanation

A single redemption can sometimes use many batches, but the program does not
go through the entire wallet every time.

Batches having the same expiry date are kept in a deque. This means that once
we are working with an expiry date, moving to the next batch is a constant-time
operation.

Each batch is added once and eventually removed once. Similarly, an expiry
date is added to the priority queue once and removed when that expiry bucket is
finished or expires.

So although one redemption might consume many batches, the same batches are
not repeatedly scanned. The total batch-processing work is therefore
O(1) amortized per batch processed.

There is still a logarithmic cost when the priority queue is changed, such as
when a new expiry date is added or an expiry bucket is removed. Grouping
batches with the same expiry date into one bucket reduces the number of heap
operations compared with putting every individual batch directly into the
priority queue.


