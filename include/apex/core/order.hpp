#pragma once

#include "types.hpp"

namespace apex::core {

struct PriceLevel;

struct Order {
    OrderId id{0};
    Price price{0};
    Quantity quantity{0};
    Quantity initialQuantity{0};
    Side side{Side::Buy};
    OrderType type{OrderType::Limit};
    TimeInForce tif{TimeInForce::GTC};
    Timestamp timestamp{0};

    // Intrusive doubly-linked list pointers for O(1) queue insertion & removal
    Order* prev{nullptr};
    Order* next{nullptr};
    PriceLevel* parentLevel{nullptr};

    [[nodiscard]] constexpr bool is_filled() const noexcept {
        return quantity == 0;
    }
};

} // namespace apex::core
