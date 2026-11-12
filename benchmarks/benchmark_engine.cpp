#include "apex/core/order_book.hpp"
#include <iostream>
#include <vector>
#include <chrono>
#include <algorithm>
#include <numeric>
#include <iomanip>

using namespace apex::core;

int main() {
    std::cout << "=========================================================\n";
    std::cout << "        APEX — High-Throughput & Latency Benchmark       \n";
    std::cout << "=========================================================\n\n";

    constexpr size_t NumWarmup = 50'000;
    constexpr size_t NumOrders = 1'000'000;

    OrderBook book;

    // Warmup phase
    for (size_t i = 1; i <= NumWarmup; ++i) {
        book.add_order(i, (i % 2 == 0) ? Side::Buy : Side::Sell, OrderType::Limit, 10000 + (i % 50), 10);
        if (i % 3 == 0) book.cancel_order(i - 1);
    }

    std::vector<uint64_t> latencies;
    latencies.reserve(NumOrders);

    std::cout << "[*] Executing " << NumOrders << " real-time order match cycles...\n";

    auto startTotal = std::chrono::high_resolution_clock::now();

    for (size_t i = 1; i <= NumOrders; ++i) {
        OrderId id = NumWarmup + i;
        Side side = (i % 2 == 0) ? Side::Buy : Side::Sell;
        Price price = 10000 + (i % 20); // dense crossing spread
        Quantity qty = 10 + (i % 5);

        auto t1 = std::chrono::high_resolution_clock::now();
        book.add_order(id, side, OrderType::Limit, price, qty);
        auto t2 = std::chrono::high_resolution_clock::now();

        uint64_t nanos = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count()
        );
        latencies.push_back(nanos);
    }

    auto endTotal = std::chrono::high_resolution_clock::now();
    double totalSeconds = std::chrono::duration<double>(endTotal - startTotal).count();
    double throughput = static_cast<double>(NumOrders) / totalSeconds;

    std::sort(latencies.begin(), latencies.end());

    uint64_t minLat = latencies.front();
    uint64_t maxLat = latencies.back();
    uint64_t p50 = latencies[static_cast<size_t>(NumOrders * 0.50)];
    uint64_t p90 = latencies[static_cast<size_t>(NumOrders * 0.90)];
    uint64_t p99 = latencies[static_cast<size_t>(NumOrders * 0.99)];
    uint64_t p999 = latencies[static_cast<size_t>(NumOrders * 0.999)];
    double avg = static_cast<double>(std::accumulate(latencies.begin(), latencies.end(), 0ULL)) / NumOrders;

    std::cout << "\n================ BENCHMARK RESULTS ================\n";
    std::cout << " Total Orders Processed : " << NumOrders << "\n";
    std::cout << " Total Time Elapsed     : " << std::fixed << std::setprecision(4) << totalSeconds << " s\n";
    std::cout << " Engine Throughput      : " << std::fixed << std::setprecision(0) << throughput << " orders/sec ("
              << std::setprecision(2) << (throughput / 1'000'000.0) << " M ops/s)\n";
    std::cout << "---------------------------------------------------\n";
    std::cout << " Latency Min            : " << minLat << " ns\n";
    std::cout << " Latency P50 (Median)   : " << p50 << " ns\n";
    std::cout << " Latency Average        : " << std::fixed << std::setprecision(1) << avg << " ns\n";
    std::cout << " Latency P90            : " << p90 << " ns\n";
    std::cout << " Latency P99            : " << p99 << " ns\n";
    std::cout << " Latency P99.9          : " << p999 << " ns\n";
    std::cout << " Latency Max            : " << maxLat << " ns\n";
    std::cout << "===================================================\n";

    return 0;
}
