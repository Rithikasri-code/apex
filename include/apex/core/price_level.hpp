#pragma once

#include "order.hpp"

namespace apex::core {

struct PriceLevel {
    Price price{0};
    Quantity totalVolume{0};
    uint32_t orderCount{0};

    Order* head{nullptr};
    Order* tail{nullptr};

    explicit PriceLevel(Price p = 0) noexcept : price(p) {}

    void push_back(Order* order) noexcept {
        order->parentLevel = this;
        order->next = nullptr;
        order->prev = tail;

        if (tail != nullptr) {
            tail->next = order;
        } else {
            head = order;
        }
        tail = order;

        totalVolume += order->quantity;
        ++orderCount;
    }

    void remove(Order* order) noexcept {
        if (order->prev != nullptr) {
            order->prev->next = order->next;
        } else {
            head = order->next;
        }

        if (order->next != nullptr) {
            order->next->prev = order->prev;
        } else {
            tail = order->prev;
        }

        totalVolume -= order->quantity;
        --orderCount;

        order->prev = nullptr;
        order->next = nullptr;
        order->parentLevel = nullptr;
    }

    [[nodiscard]] bool is_empty() const noexcept {
        return head == nullptr;
    }
};

} // namespace apex::core
