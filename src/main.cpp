#include "apex/core/order_book.hpp"
#include "apex/queue/ring_buffer.hpp"
#include <iostream>
#include <iomanip>
#include <thread>

using namespace apex::core;
using namespace apex::queue;

int main() {
    std::cout << "=========================================================\n";
    std::cout << "      APEX — Ultra-Low-Latency Order Matching Engine     \n";
    std::cout << "           C++20 / Zero-Allocation Critical Path         \n";
    std::cout << "=========================================================\n\n";

    // 1. Initialize Order Book with trade execution callback
    OrderBook book([](const ExecutionReport& report) {
        std::cout << "[TRADE EXEC] Order #" << report.orderId 
                  << " (" << to_string(report.side) << ") "
                  << "ExecQty: " << report.executedQuantity
                  << " @ Price: $" << std::fixed << std::setprecision(2) << (report.price / 100.0)
                  << " | Status: " << to_string(report.status)
                  << " | Latency: " << (current_timestamp_nanos() - report.timestamp) << " ns\n";
    });

    std::cout << "[*] Seeding resting orders into Order Book...\n";
    // Resting Asks (Sell limits)
    book.add_order(101, Side::Sell, OrderType::Limit, 10050, 50); // $100.50, qty 50
    book.add_order(102, Side::Sell, OrderType::Limit, 10050, 30); // $100.50, qty 30
    book.add_order(103, Side::Sell, OrderType::Limit, 10075, 100); // $100.75, qty 100
    book.add_order(104, Side::Sell, OrderType::Limit, 10100, 200); // $101.00, qty 200

    // Resting Bids (Buy limits)
    book.add_order(201, Side::Buy, OrderType::Limit, 10000, 80);  // $100.00, qty 80
    book.add_order(202, Side::Buy, OrderType::Limit, 9975, 120);  // $99.75, qty 120
    book.add_order(203, Side::Buy, OrderType::Limit, 9950, 150);  // $99.50, qty 150

    std::cout << "\n[+] Initial Order Book Snapshot:\n";
    std::cout << book.get_l2_snapshot().to_string();

    std::cout << "[+] Best Bid: $" << (*book.best_bid() / 100.0) 
              << " | Best Ask: $" << (*book.best_ask() / 100.0) 
              << " | Spread: $" << (*book.spread() / 100.0) << "\n\n";

    // 2. Incoming Crossing Aggressive Buy Order
    std::cout << "[*] Placing Aggressive Crossing BUY Order #301: 60 units @ $100.50...\n";
    ExecutionReport res = book.add_order(301, Side::Buy, OrderType::Limit, 10050, 60);
    std::cout << "[+] Taker Result: Order #" << res.orderId 
              << " Executed: " << res.executedQuantity 
              << " Remaining: " << res.remainingQuantity 
              << " Status: " << to_string(res.status) << "\n\n";

    std::cout << "[+] Post-Match Level 2 Snapshot:\n";
    std::cout << book.get_l2_snapshot().to_string();

    // 3. Multi-Level Market Sweep
    std::cout << "[*] Sweeping Book with Market BUY Order #302: 150 units...\n";
    book.add_order(302, Side::Buy, OrderType::Market, 0, 150);

    std::cout << "\n[+] Post-Sweep Level 2 Snapshot:\n";
    std::cout << book.get_l2_snapshot().to_string();

    // 4. Lock-Free SPSC Concurrency Demonstration
    std::cout << "[*] Testing SPSC Lock-Free Ring Buffer Ingestion Pipeline...\n";
    SpscRingBuffer<Order, 1024> queue;

    Order sampleOrder{};
    sampleOrder.id = 999;
    sampleOrder.price = 10025;
    sampleOrder.quantity = 500;
    sampleOrder.side = Side::Buy;

    if (queue.try_push(sampleOrder)) {
        std::cout << "[✓] Pushed Order #999 into lock-free ring buffer (Zero Locks)\n";
    }

    auto popped = queue.try_pop();
    if (popped.has_value()) {
        std::cout << "[✓] Consumed Order #" << popped->id 
                  << " from SPSC Queue in Consumer Thread\n";
    }

    std::cout << "\n[✓] Apex Core Engine demonstration successfully completed.\n";
    return 0;
}
