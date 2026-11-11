#pragma once

#include "types.hpp"
#include "order.hpp"
#include "price_level.hpp"
#include "memory_pool.hpp"
#include "apex/market_data/l2_snapshot.hpp"

#include <map>
#include <unordered_map>
#include <functional>
#include <optional>
#include <iostream>

namespace apex::core {

class OrderBook {
public:
    using TradeCallback = std::function<void(const ExecutionReport&)>;

    explicit OrderBook(TradeCallback tradeCallback = nullptr)
        : m_tradeCallback(std::move(tradeCallback)) {}

    ~OrderBook() = default;

    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;
    OrderBook(OrderBook&&) noexcept = default;
    OrderBook& operator=(OrderBook&&) noexcept = default;

    // Set or update execution callback
    void set_trade_callback(TradeCallback callback) noexcept {
        m_tradeCallback = std::move(callback);
    }

    // Add Limit or Market Order
    ExecutionReport add_order(
        OrderId id,
        Side side,
        OrderType type,
        Price price,
        Quantity quantity,
        TimeInForce tif = TimeInForce::GTC
    ) {
        const Timestamp now = current_timestamp_nanos();

        // 1. Validation
        if (quantity == 0 || (type == OrderType::Limit && price == 0)) {
            ExecutionReport report{id, side, price, 0, quantity, ExecutionStatus::Rejected, now};
            emit_report(report);
            return report;
        }

        if (m_orderMap.contains(id)) {
            ExecutionReport report{id, side, price, 0, quantity, ExecutionStatus::Rejected, now};
            emit_report(report);
            return report;
        }

        // 2. FOK Check: verify if complete fill is immediately available
        if (tif == TimeInForce::FOK) {
            if (!can_fill_completely(side, type, price, quantity)) {
                ExecutionReport report{id, side, price, 0, quantity, ExecutionStatus::Rejected, now};
                emit_report(report);
                return report;
            }
        }

        Quantity remainingQty = quantity;
        Quantity totalExecuted = 0;

        // 3. Match against opposing book
        if (side == Side::Buy) {
            match_buy(type, price, remainingQty, totalExecuted, id);
        } else {
            match_sell(type, price, remainingQty, totalExecuted, id);
        }

        // 4. Handle remaining quantity
        if (remainingQty == 0) {
            ExecutionReport report{id, side, price, totalExecuted, 0, ExecutionStatus::Filled, now};
            emit_report(report);
            return report;
        }

        // Immediate or Cancel: discard unfilled quantity
        if (tif == TimeInForce::IOC || type == OrderType::Market) {
            ExecutionStatus status = totalExecuted > 0 ? ExecutionStatus::PartiallyFilled : ExecutionStatus::Cancelled;
            ExecutionReport report{id, side, price, totalExecuted, remainingQty, status, now};
            emit_report(report);
            return report;
        }

        // Good 'Til Cancelled Limit Order: Rest on book
        Order* restingOrder = m_orderPool.allocate();
        restingOrder->id = id;
        restingOrder->price = price;
        restingOrder->quantity = remainingQty;
        restingOrder->initialQuantity = quantity;
        restingOrder->side = side;
        restingOrder->type = type;
        restingOrder->tif = tif;
        restingOrder->timestamp = now;

        PriceLevel* level = get_or_create_level(side, price);
        level->push_back(restingOrder);
        m_orderMap[id] = restingOrder;

        ExecutionStatus status = totalExecuted > 0 ? ExecutionStatus::PartiallyFilled : ExecutionStatus::New;
        ExecutionReport report{id, side, price, totalExecuted, remainingQty, status, now};
        emit_report(report);
        return report;
    }

    // Cancel resting order in O(1)
    bool cancel_order(OrderId id) {
        auto it = m_orderMap.find(id);
        if (it == m_orderMap.end()) {
            return false;
        }

        Order* order = it->second;
        PriceLevel* level = order->parentLevel;

        const Timestamp now = current_timestamp_nanos();
        ExecutionReport report{
            order->id,
            order->side,
            order->price,
            0,
            order->quantity,
            ExecutionStatus::Cancelled,
            now
        };

        level->remove(order);
        if (level->is_empty()) {
            remove_level(order->side, order->price);
        }

        m_orderMap.erase(it);
        m_orderPool.deallocate(order);

        emit_report(report);
        return true;
    }

    // Amend resting order (quantity decrease preserves FIFO position)
    bool amend_order(OrderId id, Price newPrice, Quantity newQuantity) {
        auto it = m_orderMap.find(id);
        if (it == m_orderMap.end() || newQuantity == 0) {
            return false;
        }

        Order* order = it->second;

        // If price is identical and quantity is reduced, maintain priority in queue
        if (order->price == newPrice && newQuantity < order->quantity) {
            Quantity delta = order->quantity - newQuantity;
            order->quantity = newQuantity;
            order->parentLevel->totalVolume -= delta;
            return true;
        }

        // Otherwise cancel and re-insert
        Side side = order->side;
        TimeInForce tif = order->tif;
        cancel_order(id);
        add_order(id, side, OrderType::Limit, newPrice, newQuantity, tif);
        return true;
    }

    [[nodiscard]] std::optional<Price> best_bid() const noexcept {
        if (m_bids.empty()) return std::nullopt;
        return m_bids.begin()->first;
    }

    [[nodiscard]] std::optional<Price> best_ask() const noexcept {
        if (m_asks.empty()) return std::nullopt;
        return m_asks.begin()->first;
    }

    [[nodiscard]] std::optional<Price> spread() const noexcept {
        auto bb = best_bid();
        auto ba = best_ask();
        if (bb.has_value() && ba.has_value() && *ba >= *bb) {
            return *ba - *bb;
        }
        return std::nullopt;
    }

    [[nodiscard]] size_t order_count() const noexcept {
        return m_orderMap.size();
    }

    template <size_t Depth = 10>
    [[nodiscard]] market_data::Level2Snapshot<Depth> get_l2_snapshot() const {
        market_data::Level2Snapshot<Depth> snapshot;
        snapshot.timestamp = current_timestamp_nanos();

        size_t idx = 0;
        for (const auto& [price, level] : m_bids) {
            if (idx >= Depth) break;
            snapshot.bids[idx] = {price, level->totalVolume, level->orderCount};
            ++idx;
        }
        snapshot.bidCount = idx;

        idx = 0;
        for (const auto& [price, level] : m_asks) {
            if (idx >= Depth) break;
            snapshot.asks[idx] = {price, level->totalVolume, level->orderCount};
            ++idx;
        }
        snapshot.askCount = idx;

        return snapshot;
    }

private:
    void match_buy(OrderType type, Price limitPrice, Quantity& remainingQty, Quantity& totalExecuted, OrderId takerId) {
        while (remainingQty > 0 && !m_asks.empty()) {
            auto bestAskIt = m_asks.begin();
            Price askPrice = bestAskIt->first;

            if (type == OrderType::Limit && askPrice > limitPrice) {
                break; // Crossing spread exhausted
            }

            PriceLevel* level = bestAskIt->second;
            Order* resting = level->head;

            while (resting != nullptr && remainingQty > 0) {
                Quantity fillQty = std::min(remainingQty, resting->quantity);
                remainingQty -= fillQty;
                resting->quantity -= fillQty;
                level->totalVolume -= fillQty;
                totalExecuted += fillQty;

                // Emit trade report for maker
                const Timestamp now = current_timestamp_nanos();
                ExecutionStatus makerStatus = resting->quantity == 0 ? ExecutionStatus::Filled : ExecutionStatus::PartiallyFilled;
                emit_report({resting->id, Side::Sell, askPrice, fillQty, resting->quantity, makerStatus, now});

                Order* nextOrder = resting->next;
                if (resting->is_filled()) {
                    level->remove(resting);
                    m_orderMap.erase(resting->id);
                    m_orderPool.deallocate(resting);
                }
                resting = nextOrder;
            }

            if (level->is_empty()) {
                m_levelPool.deallocate(level);
                m_asks.erase(bestAskIt);
            }
        }
    }

    void match_sell(OrderType type, Price limitPrice, Quantity& remainingQty, Quantity& totalExecuted, OrderId takerId) {
        while (remainingQty > 0 && !m_bids.empty()) {
            auto bestBidIt = m_bids.begin();
            Price bidPrice = bestBidIt->first;

            if (type == OrderType::Limit && bidPrice < limitPrice) {
                break; // Crossing spread exhausted
            }

            PriceLevel* level = bestBidIt->second;
            Order* resting = level->head;

            while (resting != nullptr && remainingQty > 0) {
                Quantity fillQty = std::min(remainingQty, resting->quantity);
                remainingQty -= fillQty;
                resting->quantity -= fillQty;
                level->totalVolume -= fillQty;
                totalExecuted += fillQty;

                // Emit trade report for maker
                const Timestamp now = current_timestamp_nanos();
                ExecutionStatus makerStatus = resting->quantity == 0 ? ExecutionStatus::Filled : ExecutionStatus::PartiallyFilled;
                emit_report({resting->id, Side::Buy, bidPrice, fillQty, resting->quantity, makerStatus, now});

                Order* nextOrder = resting->next;
                if (resting->is_filled()) {
                    level->remove(resting);
                    m_orderMap.erase(resting->id);
                    m_orderPool.deallocate(resting);
                }
                resting = nextOrder;
            }

            if (level->is_empty()) {
                m_levelPool.deallocate(level);
                m_bids.erase(bestBidIt);
            }
        }
    }

    bool can_fill_completely(Side side, OrderType type, Price price, Quantity requiredQty) const {
        Quantity available = 0;
        if (side == Side::Buy) {
            for (const auto& [askPrice, level] : m_asks) {
                if (type == OrderType::Limit && askPrice > price) break;
                available += level->totalVolume;
                if (available >= requiredQty) return true;
            }
        } else {
            for (const auto& [bidPrice, level] : m_bids) {
                if (type == OrderType::Limit && bidPrice < price) break;
                available += level->totalVolume;
                if (available >= requiredQty) return true;
            }
        }
        return available >= requiredQty;
    }

    PriceLevel* get_or_create_level(Side side, Price price) {
        if (side == Side::Buy) {
            auto it = m_bids.find(price);
            if (it != m_bids.end()) return it->second;
            PriceLevel* lvl = m_levelPool.allocate(price);
            m_bids[price] = lvl;
            return lvl;
        } else {
            auto it = m_asks.find(price);
            if (it != m_asks.end()) return it->second;
            PriceLevel* lvl = m_levelPool.allocate(price);
            m_asks[price] = lvl;
            return lvl;
        }
    }

    void remove_level(Side side, Price price) {
        if (side == Side::Buy) {
            auto it = m_bids.find(price);
            if (it != m_bids.end()) {
                m_levelPool.deallocate(it->second);
                m_bids.erase(it);
            }
        } else {
            auto it = m_asks.find(price);
            if (it != m_asks.end()) {
                m_levelPool.deallocate(it->second);
                m_asks.erase(it);
            }
        }
    }

    void emit_report(const ExecutionReport& report) {
        if (m_tradeCallback) {
            m_tradeCallback(report);
        }
    }

    // Bids sorted descending (highest bid first)
    std::map<Price, PriceLevel*, std::greater<Price>> m_bids;
    // Asks sorted ascending (lowest ask first)
    std::map<Price, PriceLevel*, std::less<Price>> m_asks;

    // Fast order hash map for O(1) cancel & amend
    std::unordered_map<OrderId, Order*> m_orderMap;

    // Zero-allocation pre-allocated memory pools
    MemoryPool<Order, 500'000> m_orderPool;
    MemoryPool<PriceLevel, 50'000> m_levelPool;

    TradeCallback m_tradeCallback;
};

} // namespace apex::core
