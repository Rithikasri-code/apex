#pragma once

#include "../core/types.hpp"
#include <vector>
#include <cstdint>
#include <string>
#include <sstream>

namespace apex::market_data {

enum class BookAction : uint8_t {
    Add    = 0,
    Modify = 1,
    Delete = 2
};

struct Level2Delta {
    uint64_t sequence_num{0};
    uint64_t timestamp_ns{0};
    core::Price price{0};
    core::Quantity quantity{0};
    core::Side side{core::Side::Buy};
    BookAction action{BookAction::Add};
};

class MarketDataPublisher {
public:
    MarketDataPublisher() : sequence_num_(1) {}

    void on_order_added(core::Price price, core::Quantity qty, core::Side side, uint64_t ts_ns) {
        Level2Delta delta{
            .sequence_num = sequence_num_++,
            .timestamp_ns = ts_ns,
            .price = price,
            .quantity = qty,
            .side = side,
            .action = BookAction::Add
        };
        broadcast(delta);
    }

    void on_order_modified(core::Price price, core::Quantity qty, core::Side side, uint64_t ts_ns) {
        Level2Delta delta{
            .sequence_num = sequence_num_++,
            .timestamp_ns = ts_ns,
            .price = price,
            .quantity = qty,
            .side = side,
            .action = BookAction::Modify
        };
        broadcast(delta);
    }

    void on_order_deleted(core::Price price, core::Side side, uint64_t ts_ns) {
        Level2Delta delta{
            .sequence_num = sequence_num_++,
            .timestamp_ns = ts_ns,
            .price = price,
            .quantity = 0,
            .side = side,
            .action = BookAction::Delete
        };
        broadcast(delta);
    }

    [[nodiscard]] uint64_t current_sequence() const noexcept {
        return sequence_num_;
    }

    [[nodiscard]] const std::vector<Level2Delta>& emitted_deltas() const noexcept {
        return history_;
    }

    void clear_history() {
        history_.clear();
    }

private:
    void broadcast(const Level2Delta& delta) {
        history_.push_back(delta);
    }

    uint64_t sequence_num_;
    std::vector<Level2Delta> history_;
};

} // namespace apex::market_data
