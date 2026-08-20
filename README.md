````markdown
# Assignment 6 — Loyalty Points Redemption

A C++11 implementation of a loyalty-points wallet with expiry-aware
redemption, atomic transactions, lazy expiry, comprehensive tests, and a
1-million-operation performance benchmark.

---

## Answer

```cpp
PS D:\Users\nayan\Assignment-6-Loyalty-Points-Redemption-Cpp> g++ -O3 -std=c++11 test_solution.cpp -o test_solution_cpp.exe
>> .\test_solution_cpp.exe

=== Running C++ Loyalty Points Wallet Test Suite ===
  [PASS] Case 1: Redeem from an empty wallet
  [PASS] Case 2: redeem(0) decision
  [PASS] Case 3: earn(0, ...) decision
  [PASS] Case 4: Batch with expires_on == today is usable
  [PASS] Case 5: Batch with expires_on == today - 1 day is not usable
  [PASS] Case 6: Redeem exactly full balance
  [PASS] Case 7: Redeem balance + 1 leaves wallet COMPLETELY UNCHANGED
  [PASS] Case 8: Redemption spanning three batches, partial on last
  [PASS] Case 9: Later-earned batch expires sooner
  [PASS] Case 10: Two batches with identical expiry break ties by earn order
  [PASS] Case 11: Every batch expired
  [PASS] Case 12: Call with today earlier than previous call raises invalid_argument
  [PASS] Case 13: Interleaved 1M earn + 1M redeem operations

All 13/13 C++ test cases passed successfully!

PS D:\Users\nayan\Assignment-6-Loyalty-Points-Redemption-Cpp> g++ -O3 -std=c++11 benchmark.cpp -o benchmark_cpp.exe
>> .\benchmark_cpp.exe

=== Assignment 6 C++ Benchmark — 1,000,000 Earns & 1,000,000 Redeems ===
operations: 2000000
total:      0.xxxs
balance:    0
PASS: Under 3 seconds
```

---

## 1. Overview

The wallet supports four main operations:

- `earn(points, expires_on)`
- `redeem(points, today)`
- `balance(today)`
- `expired_total(today)`

Points are stored in batches. Every batch has an expiry date.

When points are redeemed, the wallet always uses:

1. The batch with the earliest expiry date.
2. If multiple batches have the same expiry date, the batch earned first.

The implementation also guarantees that a failed redemption does not partially
modify the wallet.

---

## 2. Project Structure

```text
Assignment-6-Loyalty-Points-Redemption-Cpp/
│
├── solution.cpp
├── test_solution.cpp
├── benchmark.cpp
├── README.md
└── PROMPT_LOG.md
````

### Files

| File                | Purpose                                           |
| ------------------- | ------------------------------------------------- |
| `solution.cpp`      | Main `PointsWallet` implementation                |
| `test_solution.cpp` | 13 required correctness tests                     |
| `benchmark.cpp`     | 1M earn + 1M redeem performance benchmark         |
| `README.md`         | Design, complexity, and usage documentation       |
| `PROMPT_LOG.md`     | AI collaboration audit required by the assignment |

No external libraries are required.

---

## 3. Why C++?

The original assignment allows the team's primary language. This submission uses
C++ and is written to be compatible with C++11.

C++ is suitable for this problem because the standard library provides the
required data structures:

* `std::priority_queue`
* `std::unordered_map`
* `std::deque`
* `std::string`
* `std::chrono`

These structures make the expiry ordering and amortized processing explicit.

---

## 4. Date Representation

The implementation represents dates as strings in ISO format:

```text
YYYY-MM-DD
```

For example:

```text
2026-02-28
2026-06-30
2026-12-31
```

Because the format is fixed-width and ordered from year → month → day,
lexicographical string comparison gives chronological ordering.

For example:

```text
2026-02-28 < 2026-06-30 < 2026-12-31
```

---

## 5. Data Structure Design

The implementation uses three main structures.

### 5.1 Min-heap of expiry dates

A `priority_queue` configured as a min-heap stores distinct expiry dates.

Conceptually:

```text
expiryHeap

2026-02-28
2026-06-30
2026-12-31
```

The top of the heap is always the earliest expiry date.

---

### 5.2 Hash map of expiry buckets

An `unordered_map` maps each expiry date to its bucket:

```text
expiry date -> Bucket
```

For example:

```text
2026-02-28 -> Bucket
2026-06-30 -> Bucket
2026-12-31 -> Bucket
```

Only one heap entry is created for each distinct expiry date.

---

### 5.3 Deque inside each bucket

Each bucket contains a deque of point batches.

For example:

```text
2026-02-28 -> [50, 20]
2026-06-30 -> [100]
2026-12-31 -> [500]
```

The deque preserves the order in which batches were earned.

Therefore the two levels of ordering are:

```text
Priority Queue
      ↓
earliest expiry date
      ↓
Bucket
      ↓
Deque
      ↓
earliest earned batch for equal expiry
```

This avoids using a global FIFO queue, which would be incorrect when a
later-earned batch expires sooner.

---

## 6. Redemption Ordering

The required ordering is:

```text
1. Earliest expiry first
2. If expiry is equal → earliest earned first
```

For example:

```text
Batch A:
100 points
expires: 2026-12-31

Batch B:
50 points
expires: 2026-02-28
```

If the wallet redeems:

```text
50 points
```

Batch B must be consumed first.

The fact that Batch A was earned earlier does not matter because Batch B
expires sooner.

---

## 7. Atomic Redemption

A redemption must be atomic.

Consider:

```text
50 points  -> 2026-03-31
100 points -> 2026-06-30
```

The wallet contains 150 points.

If the user requests:

```text
151 points
```

the operation must return:

```text
false
```

and the wallet must remain unchanged.

### Implementation approach

The implementation follows these steps:

```text
1. Validate the input.
2. Update/check the current date.
3. Remove points that have already expired.
4. Check whether enough usable points exist.
5. If not enough:
       return false
       do not modify any batch
6. If enough:
       consume batches in expiry order.
```

The important part is that the availability check happens before batch
mutation.

In `solution.cpp`:

```cpp
if (usablePoints < points) {
    return false;
}
```

Only after this check does the implementation start consuming batches.

---

## 8. Lazy Expiry

The implementation does not continuously scan the wallet or use a timer.

Instead, expiry is processed lazily when a public operation needs the current
state.

A point batch is considered expired only when:

```text
expires_on < today
```

Therefore:

```text
expires_on == today
```

is still valid.

For example:

```text
expires_on = 2026-01-10
today      = 2026-01-10
```

The points are still usable.

But:

```text
expires_on = 2026-01-10
today      = 2026-01-11
```

means the points have expired.

When a bucket expires, its points are:

1. Removed from the usable balance.
2. Added to `expiredTotal`.
3. Removed from the active bucket structure.

---

## 9. Forward-Only Time

The wallet assumes that calls are made with non-decreasing `today` values.

For example:

```text
2026-01-01
2026-01-10
2026-02-01
2026-03-01
```

is valid.

But:

```text
2026-03-01
2026-02-01
```

is rejected.

The implementation throws:

```cpp
std::invalid_argument
```

for backwards time.

### Why?

The implementation uses lazy expiry and permanently removes expired batches.

For example, after moving from January to July, a batch that expired in June
may have already been deleted.

The wallet therefore cannot reconstruct an old historical state.

Rejecting backwards time prevents incorrect historical queries.

---

## 10. Zero and Negative Values

### `earn(0, ...)`

This is a no-op.

```cpp
w.earn(0, "2026-12-31");
```

does not add a batch.

---

### `redeem(0, ...)`

This returns:

```text
true
```

and does not consume points.

---

### Negative points

Negative values are rejected using:

```cpp
std::invalid_argument
```

This applies to both:

```cpp
earn()
```

and:

```cpp
redeem()
```

---

## 11. Required Test Cases

The test suite contains the required edge cases.

### Case 1 — Empty wallet

Redeeming from an empty wallet fails and the balance remains zero.

### Case 2 — Redeem zero

Redeeming zero points succeeds without changing the balance.

### Case 3 — Earn zero

Earning zero points does not create a batch.

### Case 4 — Expiry is inclusive

Points whose expiry date equals `today` are still usable.

### Case 5 — Expired yesterday

Points whose expiry date is before `today` are removed and counted as expired.

### Case 6 — Redeem full balance

The entire available balance can be redeemed.

### Case 7 — Failed redemption is atomic

Trying to redeem more points than available fails without partially consuming
the wallet.

### Case 8 — Multiple batches and partial consumption

A redemption can consume multiple batches and partially consume the final
batch.

### Case 9 — Later-earned points with earlier expiry

The earlier expiry batch is consumed first even if it was earned later.

### Case 10 — Same expiry date

When expiry dates are equal, the batch earned earlier is consumed first.

### Case 11 — Everything expired

All expired batches are removed and counted correctly.

### Case 12 — Backwards time

A call using a date earlier than the previous date raises
`std::invalid_argument`.

### Case 13 — Large workload

The implementation is tested with:

```text
1,000,000 earn operations
+
1,000,000 redeem operations
```

with the operations interleaved.

---

## 12. Complexity Analysis

Let:

```text
b = number of active batches
d = number of distinct expiry dates
```

### `earn()`

For an existing expiry date:

```text
O(1)
```

The batch is appended to the deque.

For a new expiry date:

```text
O(log d)
```

because the new expiry date is inserted into the min-heap.

---

### `balance()`

If no expiry bucket needs to be removed:

```text
O(1)
```

Expired buckets are processed lazily.

Each expiry bucket is removed only once, so the expiry-processing work is
amortized across the lifetime of the wallet.

---

### `expired_total()`

Uses the same lazy-expiry mechanism as `balance()`.

If no new bucket expires:

```text
O(1)
```

Expired buckets are removed only once.

---

### `redeem()`

A redemption may consume several batches.

Moving from one batch to the next within the same expiry bucket is:

```text
O(1)
```

because the batches are stored in a deque.

When an expiry bucket becomes empty, its expiry date is removed from the
priority queue:

```text
O(log d)
```

Therefore the batch-processing work is:

```text
O(1) amortized per consumed batch
```

with additional logarithmic heap operations when expiry dates are inserted
or removed.

---

### Space

The active wallet requires:

```text
O(b + d)
```

where:

```text
b = active batches
d = distinct expiry dates
```

---

## 13. Amortized Analysis

A single `redeem()` call can consume many batches.

However, the implementation does not scan the complete wallet for every
redemption.

Each active batch is:

```text
inserted once
     ↓
processed
     ↓
removed once
```

Similarly, each distinct expiry date is inserted into the heap and removed
when its bucket is exhausted or expires.

Therefore the total amount of batch-processing work across the lifetime of
the wallet is bounded by the number of batches.

This gives constant amortized processing per batch consumed.

There is still an `O(log d)` heap cost when a new distinct expiry date is
introduced or when an expiry bucket is removed.

Grouping batches with the same expiry date into one bucket avoids paying a
heap operation for every individual batch.

---

## 14. Build and Run

The implementation is compatible with C++11.

### Compile the tests

```powershell
g++ -std=c++11 -O2 test_solution.cpp -o tests
```

### Run the tests

```powershell
.\tests.exe
```

Expected:

```text
All 13 tests passed.
```

---

## 15. Run the Benchmark

Compile:

```powershell
g++ -std=c++11 -O2 benchmark.cpp -o benchmark
```

Run:

```powershell
.\benchmark.exe
```

The benchmark performs:

```text
1,000,000 earns
+
1,000,000 redeems
=
2,000,000 total operations
```

The benchmark also checks that the total execution time is below:

```text
3 seconds
```

Expected output is similar to:

```text
earn:   0.xxxs
redeem: 0.xxxs
total:  0.xxxs
balance: 0
PASS: Under 3 seconds
```

The exact timing depends on the machine.

---

## 16. AI Collaboration Audit

The assignment requires an AI collaboration audit covering:

* 7.1 — Decide the ordering and predict the failure
* 7.2 — FIFO trap
* 7.3 — Atomicity audit
* 7.4 — Hidden assumption
* 7.5 — Amortized complexity

These are documented separately in:

```text
PROMPT_LOG.md
```

The prompt log describes the reasoning used to identify the expiry-ordering
ambiguity, atomicity requirement, forward-only time assumption, and amortized
complexity.

---

## 17. Final Submission

The final submission contains only:

```text
Assignment-6-Loyalty-Points-Redemption-Cpp/
│
├── solution.cpp
├── test_solution.cpp
├── benchmark.cpp
├── README.md
└── PROMPT_LOG.md
```

No external libraries are required.

Compiled binaries such as:

```text
tests.exe
benchmark.exe
```

should not be committed to the repository.

---

## 18. Summary

The implementation uses:

```text
             Priority Queue
                   │
                   ▼
          Earliest Expiry Date
                   │
                   ▼
          Unordered Map Bucket
                   │
                   ▼
                Deque
                   │
                   ▼
          Earn Order for Ties
```

This design provides:

* earliest-expiry redemption
* earn-order tie breaking
* partial batch consumption
* lazy expiry
* atomic failed redemption
* forward-only time handling
* efficient large-scale processing
* no external dependencies

The implementation is designed to satisfy the required correctness tests and
the 1,000,000 earn + 1,000,000 redeem performance requirement.

---

Made by Pratyush