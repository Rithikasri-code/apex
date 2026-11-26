#include <iostream>
#include <chrono>
#include <vector>
#include "../include/apex/core/order_book.hpp"
#include "../include/apex/protocol/fix_parser.hpp"
#include "../include/apex/protocol/fix_generator.hpp"

using namespace apex::core;
using namespace apex::protocol;

int main() {
    std::cout << "=========================================================\n";
    std::cout << " Apex End-to-End FIX 4.2 -> Matching Engine Benchmark   \n";
    std::cout << "=========================================================\n";

    constexpr size_t NUM_MESSAGES = 500'000;
    std::cout << "Generating " << NUM_MESSAGES << " FIX 4.2 NewOrderSingle packets...\n";

    std::vector<std::string> raw_packets;
    raw_packets.reserve(NUM_MESSAGES);

    for (size_t i = 0; i < NUM_MESSAGES; ++i) {
        char side = (i % 2 == 0) ? side::Buy : side::Sell;
        int64_t price = 64000 + (i % 100);
        uint32_t qty = 10 + (i % 50);

        std::string pkt = "8=FIX.4.2|9=70|35=D|49=CLIENT|56=APEX|34=" + std::to_string(i + 1) +
                          "|11=ORD-" + std::to_string(i) + "|55=BTC-USD|54=" + std::string(1, side) +
                          "|38=" + std::to_string(qty) + "|44=" + std::to_string(price) + "|40=2|59=1|10=000|";
        for (char& c : pkt) {
            if (c == '|') c = SOH;
        }
        raw_packets.push_back(std::move(pkt));
    }

    OrderBook book("BTC-USD");
    FixParser::ParsedMessage parsed_msg;

    std::cout << "Starting benchmark: Parsing FIX -> Routing -> OrderBook matching...\n";
    auto start = std::chrono::steady_clock::now();

    size_t processed = 0;
    for (const auto& pkt : raw_packets) {
        if (FixParser::parse(pkt, parsed_msg)) {
            Side side = (parsed_msg.get_field(tags::Side)->as_char() == side::Buy) ? Side::Buy : Side::Sell;
            Price px = parsed_msg.get_field(tags::Price)->as_int();
            Quantity qty = static_cast<Quantity>(parsed_msg.get_field(tags::OrderQty)->as_int());

            book.add_order(static_cast<OrderId>(processed + 1), side, OrderType::Limit, px, qty);
            processed++;
        }
    }

    auto end = std::chrono::steady_clock::now();
    auto elapsed_us = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
    double elapsed_s = static_cast<double>(elapsed_us) / 1'000'000.0;
    double throughput = static_cast<double>(processed) / elapsed_s;

    std::cout << "Processed:   " << processed << " FIX messages\n";
    std::cout << "Duration:    " << elapsed_s << " seconds\n";
    std::cout << "Throughput:  " << static_cast<uint64_t>(throughput) << " msg/sec\n";
    std::cout << "Avg Latency: " << (static_cast<double>(elapsed_us * 1000) / processed) << " ns/msg\n";
    std::cout << "=========================================================\n";

    return 0;
}
