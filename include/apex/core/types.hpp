#pragma once

#include <cstdint>
#include <string_view>
#include <chrono>

namespace apex::core {

using OrderId = uint64_t;
using Price = uint64_t;       // Fixed-point price (e.g. 100.50 -> 10050 with 2 decimal places)
using Quantity = uint32_t;
using Timestamp = uint64_t;    // Nanoseconds since epoch

enum class Side : uint8_t {
    Buy = 0,
    Sell = 1
};

[[nodiscard]] constexpr std::string_view to_string(Side side) noexcept {
    return side == Side::Buy ? "BUY" : "SELL";
}

enum class OrderType : uint8_t {
    Limit = 0,
    Market = 1
};

enum class TimeInForce : uint8_t {
    GTC = 0,   // Good 'Til Cancelled
    IOC = 1,   // Immediate or Cancel
    FOK = 2    // Fill or Kill
};

enum class ExecutionStatus : uint8_t {
    New = 0,
    PartiallyFilled = 1,
    Filled = 2,
    Cancelled = 3,
    Rejected = 4
};

[[nodiscard]] constexpr std::string_view to_string(ExecutionStatus status) noexcept {
    switch (status) {
        case ExecutionStatus::New: return "NEW";
        case ExecutionStatus::PartiallyFilled: return "PARTIAL";
        case ExecutionStatus::Filled: return "FILLED";
        case ExecutionStatus::Cancelled: return "CANCELLED";
        case ExecutionStatus::Rejected: return "REJECTED";
        default: return "UNKNOWN";
    }
}

struct ExecutionReport {
    OrderId orderId{0};
    Side side{Side::Buy};
    Price price{0};
    Quantity executedQuantity{0};
    Quantity remainingQuantity{0};
    ExecutionStatus status{ExecutionStatus::New};
    Timestamp timestamp{0};
};

[[nodiscard]] inline Timestamp current_timestamp_nanos() noexcept {
    return static_cast<Timestamp>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()
        ).count()
    );
}

} // namespace apex::core
