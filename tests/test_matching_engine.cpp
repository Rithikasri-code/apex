#include "apex/core/order_book.hpp"
#include "apex/queue/ring_buffer.hpp"
#include <cassert>
#include <iostream>
#include <vector>

using namespace apex::core;
using namespace apex::queue;

void test_basic_placement() {
    OrderBook book;
    book.add_order(1, Side::Buy, OrderType::Limit, 10000, 10);
    book.add_order(2, Side::Sell, OrderType::Limit, 10050, 15);

    assert(book.best_bid().value() == 10000);
    assert(book.best_ask().value() == 10050);
    assert(book.spread().value() == 50);
    assert(book.order_count() == 2);
    std::cout << "[PASS] test_basic_placement\n";
}

void test_crossing_execution() {
    OrderBook book;
    book.add_order(1, Side::Sell, OrderType::Limit, 10000, 20);

    // Taker Buy crosses sell
    ExecutionReport rep = book.add_order(2, Side::Buy, OrderType::Limit, 10000, 20);
    assert(rep.status == ExecutionStatus::Filled);
    assert(rep.executedQuantity == 20);
    assert(rep.remainingQuantity == 0);
    assert(book.order_count() == 0);
    std::cout << "[PASS] test_crossing_execution\n";
}

void test_partial_fill() {
    OrderBook book;
    book.add_order(1, Side::Sell, OrderType::Limit, 10000, 50);

    // Taker Buy crosses only 20
    ExecutionReport rep = book.add_order(2, Side::Buy, OrderType::Limit, 10000, 20);
    assert(rep.status == ExecutionStatus::Filled);
    assert(rep.executedQuantity == 20);
    assert(book.order_count() == 1); // Resting sell remains with 30

    auto l2 = book.get_l2_snapshot();
    assert(l2.asks[0].volume == 30);
    std::cout << "[PASS] test_partial_fill\n";
}

void test_cancel_order() {
    OrderBook book;
    book.add_order(1, Side::Buy, OrderType::Limit, 9900, 100);
    assert(book.order_count() == 1);

    bool cancelled = book.cancel_order(1);
    assert(cancelled == true);
    assert(book.order_count() == 0);
    assert(!book.best_bid().has_value());
    std::cout << "[PASS] test_cancel_order\n";
}

void test_ioc_cancellation() {
    OrderBook book;
    book.add_order(1, Side::Sell, OrderType::Limit, 10000, 15);

    // IOC Buy for 50: Should fill 15, cancel remaining 35
    ExecutionReport rep = book.add_order(2, Side::Buy, OrderType::Limit, 10000, 50, TimeInForce::IOC);
    assert(rep.status == ExecutionStatus::PartiallyFilled);
    assert(rep.executedQuantity == 15);
    assert(rep.remainingQuantity == 35);
    assert(book.order_count() == 0);
    std::cout << "[PASS] test_ioc_cancellation\n";
}

void test_fok_rejection() {
    OrderBook book;
    book.add_order(1, Side::Sell, OrderType::Limit, 10000, 20);

    // FOK Buy for 50: Available is only 20 -> Must reject immediately with 0 fills
    ExecutionReport rep = book.add_order(2, Side::Buy, OrderType::Limit, 10000, 50, TimeInForce::FOK);
    assert(rep.status == ExecutionStatus::Rejected);
    assert(rep.executedQuantity == 0);
    assert(book.order_count() == 1); // Resting 20 untouched
    std::cout << "[PASS] test_fok_rejection\n";
}

void test_amend_order() {
    OrderBook book;
    book.add_order(1, Side::Buy, OrderType::Limit, 10000, 100);

    // Reduce volume: maintains FIFO position
    bool amended = book.amend_order(1, 10000, 60);
    assert(amended == true);
    auto l2 = book.get_l2_snapshot();
    assert(l2.bids[0].volume == 60);
    std::cout << "[PASS] test_amend_order\n";
}

void test_spsc_ring_buffer() {
    SpscRingBuffer<uint64_t, 16> queue;
    for (uint64_t i = 1; i <= 10; ++i) {
        assert(queue.try_push(i));
    }
    assert(queue.size() == 10);

    for (uint64_t i = 1; i <= 10; ++i) {
        auto val = queue.try_pop();
        assert(val.has_value());
        assert(*val == i);
    }
    assert(queue.empty());
    std::cout << "[PASS] test_spsc_ring_buffer\n";
}

int main() {
    std::cout << "Running Apex Matching Engine Unit Tests...\n";
    test_basic_placement();
    test_crossing_execution();
    test_partial_fill();
    test_cancel_order();
    test_ioc_cancellation();
    test_fok_rejection();
    test_amend_order();
    test_spsc_ring_buffer();
    std::cout << "\n[ALL TESTS PASSED] 8/8 test suites verified successfully.\n";
    return 0;
}
