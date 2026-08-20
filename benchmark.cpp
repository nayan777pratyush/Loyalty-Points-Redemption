#include "solution.cpp"

#include <chrono>
#include <iostream>

int main() {

    // C++11 compatible
    const int N = 1000000;

    PointsWallet w;

    const auto start =
        std::chrono::steady_clock::now();

    // 1,000,000 earns interleaved with
    // 1,000,000 redeems.
    //
    // Each iteration performs:
    //   1 earn
    //   1 redeem
    //
    // Therefore the total workload is:
    //   2,000,000 operations.

    for (int i = 0; i < N; ++i) {

        w.earn(
            1,
            "2027-01-01"
        );

        if (!w.redeem(
                1,
                "2026-01-01"
            )) {

            std::cerr
                << "Unexpected failed redemption\n";

            return 1;
        }
    }

    const auto end =
        std::chrono::steady_clock::now();

    const double totalSeconds =
        std::chrono::duration<double>(
            end - start
        ).count();

    const long long finalBalance =
        w.balance("2026-01-01");

    std::cout
        << "operations: "
        << (2LL * N)
        << "\n";

    std::cout
        << "total:      "
        << totalSeconds
        << "s\n";

    std::cout
        << "balance:    "
        << finalBalance
        << "\n";

    if (finalBalance != 0) {

        std::cerr
            << "FAIL: Final balance should be 0\n";

        return 1;
    }

    if (totalSeconds < 3.0) {

        std::cout
            << "PASS: Under 3 seconds\n";

        return 0;
    }

    std::cout
        << "FAIL: Over 3 seconds\n";

    return 2;
}