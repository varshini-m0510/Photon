#pragma once

#include "types.h"
#include <map>
#include <deque>
#include <memory>
#include <vector>

class OrderBook {
public:
    OrderBook();

    void add_order(const Order& order);
    void remove_order(OrderId order_id);
    std::optional<Order> get_order(OrderId order_id) const;
    std::optional<Order> get_best_bid() const;
    std::optional<Order> get_best_ask() const;
    std::vector<Order> get_bid_levels() const;
    std::vector<Order> get_ask_levels() const;

    bool has_orders() const;
    size_t get_bid_count() const;
    size_t get_ask_count() const;

private:
    using PriceLevel = std::deque<Order>;

    std::map<OrderId, Order> all_orders;
    std::map<Price, PriceLevel, std::greater<Price>> bid_book;
    std::map<Price, PriceLevel> ask_book;

    void update_order(OrderId order_id, const Order& updated_order);
};
