#include <iostream>
#include <cassert>
#include "../include/apex/market_data/market_data_publisher.hpp"

using namespace apex::market_data;
using namespace apex::core;

void test_publisher_delta_stream() {
    std::cout << "[Test] Level 2 Market Data Stream... ";
    MarketDataPublisher pub;

    pub.on_order_added(64000, 100, Side::Buy, 1000000000);
    pub.on_order_added(64005, 50, Side::Buy, 1000000010);
    pub.on_order_modified(64000, 150, Side::Buy, 1000000020);
    pub.on_order_deleted(64005, Side::Buy, 1000000030);

    const auto& deltas = pub.emitted_deltas();
    assert(deltas.size() == 4);

    assert(deltas[0].sequence_num == 1);
    assert(deltas[0].action == BookAction::Add);
    assert(deltas[0].price == 64000);
    assert(deltas[0].quantity == 100);

    assert(deltas[1].sequence_num == 2);
    assert(deltas[2].action == BookAction::Modify);
    assert(deltas[2].quantity == 150);

    assert(deltas[3].sequence_num == 4);
    assert(deltas[3].action == BookAction::Delete);

    std::cout << "PASSED\n";
}

int main() {
    std::cout << "=== Apex Market Data Suite ===\n";
    test_publisher_delta_stream();
    std::cout << "Market data publisher tests passed successfully!\n";
    return 0;
}
