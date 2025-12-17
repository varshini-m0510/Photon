#include "order_book.h"
#include <algorithm>

OrderBook::OrderBook() {}

void OrderBook::add_order(const Order& order) {
    all_orders[order.id] = order;

    if (order.side == OrderSide::BUY) {
        bid_book[order.price].push_back(order);
    } else {
        ask_book[order.price].push_back(order);
    }
}

void OrderBook::remove_order(OrderId order_id) {
    auto it = all_orders.find(order_id);
    if (it == all_orders.end()) return;

    const Order& order = it->second;

    if (order.side == OrderSide::BUY) {
        auto bid_it = bid_book.find(order.price);
        if (bid_it != bid_book.end()) {
            auto& level = bid_it->second;
            level.erase(
                std::remove_if(level.begin(), level.end(),
                    [order_id](const Order& o) { return o.id == order_id; }),
                level.end()
            );
            if (level.empty()) {
                bid_book.erase(bid_it);
            }
        }
    } else {
        auto ask_it = ask_book.find(order.price);
        if (ask_it != ask_book.end()) {
            auto& level = ask_it->second;
            level.erase(
                std::remove_if(level.begin(), level.end(),
                    [order_id](const Order& o) { return o.id == order_id; }),
                level.end()
            );
            if (level.empty()) {
                ask_book.erase(ask_it);
            }
        }
    }

    all_orders.erase(it);
}

std::optional<Order> OrderBook::get_order(OrderId order_id) const {
    auto it = all_orders.find(order_id);
    if (it == all_orders.end()) {
        return std::nullopt;
    }
    return it->second;
}

void OrderBook::update_order(OrderId order_id, const Order& updated_order) {
    auto it = all_orders.find(order_id);
    if (it != all_orders.end()) {
        it->second = updated_order;
    }
}

std::optional<Order> OrderBook::get_best_bid() const {
    if (bid_book.empty()) return std::nullopt;
    auto& level = bid_book.begin()->second;
    if (level.empty()) return std::nullopt;
    return level.front();
}

std::optional<Order> OrderBook::get_best_ask() const {
    if (ask_book.empty()) return std::nullopt;
    auto& level = ask_book.begin()->second;
    if (level.empty()) return std::nullopt;
    return level.front();
}

std::vector<Order> OrderBook::get_bid_levels() const {
    std::vector<Order> result;
    for (const auto& pair : bid_book) {
        for (const auto& order : pair.second) {
            result.push_back(order);
        }
    }
    return result;
}

std::vector<Order> OrderBook::get_ask_levels() const {
    std::vector<Order> result;
    for (const auto& pair : ask_book) {
        for (const auto& order : pair.second) {
            result.push_back(order);
        }
    }
    return result;
}

bool OrderBook::has_orders() const {
    return !bid_book.empty() || !ask_book.empty();
}

size_t OrderBook::get_bid_count() const {
    size_t count = 0;
    for (const auto& pair : bid_book) {
        count += pair.second.size();
    }
    return count;
}

size_t OrderBook::get_ask_count() const {
    size_t count = 0;
    for (const auto& pair : ask_book) {
        count += pair.second.size();
    }
    return count;
}
