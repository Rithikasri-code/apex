#pragma once

#include "apex/core/types.hpp"
#include <vector>
#include <array>
#include <iomanip>
#include <sstream>

namespace apex::market_data {

struct Level2Entry {
    core::Price price{0};
    core::Quantity volume{0};
    uint32_t orderCount{0};
};

template <size_t MaxDepth = 10>
struct Level2Snapshot {
    core::Timestamp timestamp{0};
    std::array<Level2Entry, MaxDepth> bids{};
    std::array<Level2Entry, MaxDepth> asks{};
    size_t bidCount{0};
    size_t askCount{0};

    [[nodiscard]] std::string to_string() const {
        std::ostringstream ss;
        ss << "================ LEVEL 2 MARKET SNAPSHOT ================\n";
        ss << " Timestamp: " << timestamp << " ns\n";
        ss << "---------------------------------------------------------\n";
        ss << "       BIDS (Vol / Count)    |       ASKS (Vol / Count)    \n";
        ss << "---------------------------------------------------------\n";

        size_t maxRows = std::max(bidCount, askCount);
        for (size_t i = 0; i < maxRows; ++i) {
            // Bid side
            if (i < bidCount) {
                ss << std::setw(8) << bids[i].price << " (" 
                   << std::setw(6) << bids[i].volume << " / " 
                   << std::setw(2) << bids[i].orderCount << ") | ";
            } else {
                ss << "                             | ";
            }

            // Ask side
            if (i < askCount) {
                ss << std::setw(8) << asks[i].price << " (" 
                   << std::setw(6) << asks[i].volume << " / " 
                   << std::setw(2) << asks[i].orderCount << ")\n";
            } else {
                ss << "\n";
            }
        }
        ss << "=========================================================\n";
        return ss.str();
    }
};

} // namespace apex::market_data
