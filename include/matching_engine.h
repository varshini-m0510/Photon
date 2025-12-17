#pragma once

#include "types.h"
#include "order_book.h"
#include <vector>
#include <functional>
#include <memory>

class MatchingEngine {
public:
    MatchingEngine();

    OrderId submit_order(OrderType type, OrderSide side, Price price, Quantity quantity);
    void cancel_order(OrderId order_id);

    const std::vector<MarketEvent>& get_events() const;
    void clear_events();

    OrderBook& get_order_book();
    const OrderBook& get_order_book() const;

    std::vector<Trade> get_trades() const;

    using EventCallback = std::function<void(const MarketEvent&)>;
    void set_event_callback(EventCallback callback);

private:
    OrderBook order_book;
    std::vector<Trade> trades;
    std::vector<MarketEvent> events;
    OrderId next_order_id;
    TradeId next_trade_id;
    Timestamp current_timestamp;
    EventCallback event_callback;

    Timestamp get_timestamp();
    OrderId generate_order_id();
    TradeId generate_trade_id();

    bool validate_order(OrderType type, OrderSide side, Price price, Quantity quantity) const;
    void process_order(Order& incoming_order);
    void match_order(Order& incoming_order);
    void match_against_bid(Order& incoming_order);
    void match_against_ask(Order& incoming_order);
    void add_event(EventType type, const std::string& data);
    void publish_order_event(OrderStatus status, const Order& order);
    void publish_trade_event(const Trade& trade);
    void publish_best_update(OrderSide side);
};
