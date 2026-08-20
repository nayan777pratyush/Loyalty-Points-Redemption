#include "solution.cpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

void test1_empty_wallet() {

    PointsWallet w;

    assert(!w.redeem(10, "2026-01-01"));

    assert(w.balance("2026-01-01") == 0);

    assert(w.expired_total("2026-01-01") == 0);
}


void test2_redeem_zero() {

    PointsWallet w;

    w.earn(100, "2026-12-31");

    assert(w.redeem(0, "2026-01-01"));

    assert(w.balance("2026-01-01") == 100);
}


void test3_earn_zero() {

    PointsWallet w;

    w.earn(0, "2026-12-31");

    assert(w.balance("2026-01-01") == 0);
}


void test4_expiry_inclusive() {

    PointsWallet w;

    w.earn(100, "2026-01-10");

    // expires_on == today is still valid
    assert(w.balance("2026-01-10") == 100);
}


void test5_expired_yesterday() {

    PointsWallet w;

    w.earn(100, "2026-01-09");

    assert(w.balance("2026-01-10") == 0);

    assert(w.expired_total("2026-01-10") == 100);
}


void test6_redeem_full_balance() {

    PointsWallet w;

    w.earn(100, "2026-12-31");

    assert(w.redeem(100, "2026-01-01"));

    assert(w.balance("2026-01-01") == 0);
}


void test7_failed_redeem_atomic() {

    PointsWallet w;

    w.earn(50, "2026-03-31");

    w.earn(100, "2026-06-30");

    long long beforeBalance =
        w.balance("2026-01-01");

    long long beforeExpired =
        w.expired_total("2026-01-01");

    // Only 150 points exist.
    // Asking for 151 must fail.
    assert(!w.redeem(151, "2026-01-01"));

    // Wallet must remain unchanged.
    assert(
        w.balance("2026-01-01")
        == beforeBalance
    );

    assert(
        w.expired_total("2026-01-01")
        == beforeExpired
    );
}


void test8_three_batches_partial_last() {

    PointsWallet w;

    w.earn(20, "2026-01-10");

    w.earn(30, "2026-01-20");

    w.earn(100, "2026-01-30");

    // Consume:
    // 20 from first
    // 30 from second
    // 20 from third
    assert(
        w.redeem(70, "2026-01-01")
    );

    assert(
        w.balance("2026-01-01")
        == 80
    );

    assert(
        w.redeem(80, "2026-01-01")
    );

    assert(
        w.balance("2026-01-01")
        == 0
    );
}


void test9_later_earned_sooner_expiry() {

    PointsWallet w;

    // Earned first but expires later.
    w.earn(100, "2026-12-31");

    // Earned second but expires sooner.
    w.earn(50, "2026-02-28");

    // Must consume February batch first.
    assert(
        w.redeem(50, "2026-01-01")
    );

    assert(
        w.balance("2026-01-01")
        == 100
    );
}


void test10_same_expiry_earn_order() {

    PointsWallet w;

    w.earn(40, "2026-12-31");

    w.earn(60, "2026-12-31");

    // Same expiry -> older earned batch first.
    assert(
        w.redeem(40, "2026-01-01")
    );

    assert(
        w.balance("2026-01-01")
        == 60
    );
}


void test11_everything_expired() {

    PointsWallet w;

    w.earn(50, "2026-01-01");

    w.earn(70, "2026-01-02");

    assert(
        w.balance("2026-01-03")
        == 0
    );

    assert(
        w.expired_total("2026-01-03")
        == 120
    );
}


void test12_backwards_time() {

    PointsWallet w;

    w.earn(100, "2026-12-31");

    assert(
        w.balance("2026-06-01")
        == 100
    );

    bool threw = false;

    try {

        w.balance("2026-05-01");

    } catch (const std::invalid_argument&) {

        threw = true;
    }

    assert(threw);
}


void test13_large_workload() {

    PointsWallet w;

    const int N = 1000000;

    for (int i = 0; i < N; ++i) {

        w.earn(
            1,
            "2027-12-31"
        );

        assert(
            w.redeem(
                1,
                "2026-01-01"
            )
        );
    }

    assert(
        w.balance("2026-01-01")
        == 0
    );
}


int main() {

    test1_empty_wallet();

    test2_redeem_zero();

    test3_earn_zero();

    test4_expiry_inclusive();

    test5_expired_yesterday();

    test6_redeem_full_balance();

    test7_failed_redeem_atomic();

    test8_three_batches_partial_last();

    test9_later_earned_sooner_expiry();

    test10_same_expiry_earn_order();

    test11_everything_expired();

    test12_backwards_time();

    test13_large_workload();

    std::cout
        << "All 13 tests passed."
        << std::endl;

    return 0;
}