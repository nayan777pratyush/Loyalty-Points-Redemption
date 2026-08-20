#include <cassert>
#include <cstdint>
#include <deque>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>

using Points = std::int64_t;
using Date = std::string;

// ISO format YYYY-MM-DD.
// Lexicographical comparison works correctly for this format.

class PointsWallet {
private:

    struct Bucket {
        std::deque<Points> batches;
        Points total;

        Bucket() : total(0) {}
    };

    // Min heap containing DISTINCT expiry dates.
    std::priority_queue<
        Date,
        std::vector<Date>,
        std::greater<Date>
    > expiryHeap;

    // expiry date -> batches with that expiry
    std::unordered_map<Date, Bucket> buckets;

    Points usablePoints;
    Points expiredTotal;

    Date lastToday;
    bool hasLastToday;

    void checkTime(const Date& today) {

        if (hasLastToday && today < lastToday) {
            throw std::invalid_argument(
                "today must be non-decreasing"
            );
        }

        lastToday = today;
        hasLastToday = true;
    }

    void expire(const Date& today) {

        // Expiry is inclusive.
        // expires_on == today is still usable.

        while (!expiryHeap.empty() &&
               expiryHeap.top() < today) {

            Date expiresOn = expiryHeap.top();
            expiryHeap.pop();

            std::unordered_map<Date, Bucket>::iterator it =
                buckets.find(expiresOn);

            assert(it != buckets.end());

            expiredTotal += it->second.total;
            usablePoints -= it->second.total;

            buckets.erase(it);
        }
    }

public:

    PointsWallet()
        : usablePoints(0),
          expiredTotal(0),
          hasLastToday(false) {
    }

    // earn(0, ...) -> no-op
    void earn(Points points, const Date& expiresOn) {

        if (points < 0) {
            throw std::invalid_argument(
                "points must be non-negative"
            );
        }

        if (points == 0) {
            return;
        }

        // If the wallet has already moved beyond this expiry date,
        // these newly earned points are immediately expired.

        if (hasLastToday && expiresOn < lastToday) {
            expiredTotal += points;
            return;
        }

        std::unordered_map<Date, Bucket>::iterator it =
            buckets.find(expiresOn);

        // First batch for this expiry date
        if (it == buckets.end()) {

            Bucket newBucket;

            std::pair<
                std::unordered_map<Date, Bucket>::iterator,
                bool
            > result =
                buckets.insert(
                    std::make_pair(expiresOn, newBucket)
                );

            it = result.first;

            expiryHeap.push(expiresOn);
        }

        // Preserve earn order for equal expiry dates.
        it->second.batches.push_back(points);

        it->second.total += points;

        usablePoints += points;
    }

    // redeem(0, today) -> true, no state change
    bool redeem(Points points, const Date& today) {

        if (points < 0) {
            throw std::invalid_argument(
                "points must be non-negative"
            );
        }

        checkTime(today);

        if (points == 0) {
            return true;
        }

        // Remove expired batches first.
        expire(today);

        // IMPORTANT:
        // Check whether redemption is possible BEFORE
        // modifying any batch.
        //
        // This guarantees atomicity.

        if (usablePoints < points) {
            return false;
        }

        Points remaining = points;

        while (remaining > 0) {

            Date expiresOn = expiryHeap.top();

            std::unordered_map<Date, Bucket>::iterator it =
                buckets.find(expiresOn);

            assert(it != buckets.end());

            Bucket& bucket = it->second;

            Points take =
                std::min(
                    bucket.batches.front(),
                    remaining
                );

            // Consume points
            bucket.batches.front() -= take;
            bucket.total -= take;

            usablePoints -= take;
            remaining -= take;

            // Batch completely consumed
            if (bucket.batches.front() == 0) {
                bucket.batches.pop_front();
            }

            // No more batches for this expiry date
            if (bucket.batches.empty()) {

                expiryHeap.pop();

                buckets.erase(it);
            }
        }

        return true;
    }

    Points balance(const Date& today) {

        checkTime(today);

        expire(today);

        return usablePoints;
    }

    Points expired_total(const Date& today) {

        checkTime(today);

        expire(today);

        return expiredTotal;
    }
};