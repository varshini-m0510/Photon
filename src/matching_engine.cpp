#include "matching_engine.h"
#include <chrono>
#include <sstream>
#include <iomanip>

MatchingEngine::MatchingEngine()
    : next_order_id(1), next_trade_id(1), current_timestamp(0), event_callback(nullptr) {}

Timestamp MatchingEngine::get_timestamp() {
    return ++current_timestamp;
}

OrderId MatchingEngine::generate_order_id() {
    return next_order_id++;
}

TradeId MatchingEngine::generate_trade_id() {
    return next_trade_id++;
}

bool MatchingEngine::validate_order(OrderType type, OrderSide, Price price, Quantity quantity) const {
    if (quantity == 0) return false;
    if (type == OrderType::LIMIT && price == 0) return false;
    return true;
}

OrderId MatchingEngine::submit_order(OrderType type, OrderSide side, Price price, Quantity quantity) {
    if (!validate_order(type, side, price, quantity)) {
        add_event(EventType::ORDER_REJECTED, "Invalid order parameters");
        return 0;
    }

    Order incoming_order;
    incoming_order.id = generate_order_id();
    incoming_order.type = type;
    incoming_order.side = side;
    incoming_order.price = (type == OrderType::MARKET) ? 0 : price;
    incoming_order.quantity = quantity;
    incoming_order.filled_quantity = 0;
    incoming_order.timestamp = get_timestamp();
    incoming_order.status = OrderStatus::PENDING;

    process_order(incoming_order);
    return incoming_order.id;
}

void MatchingEngine::process_order(Order& incoming_order) {
    match_order(incoming_order);

    if (incoming_order.remaining() > 0 && incoming_order.type == OrderType::LIMIT) {
        incoming_order.status = incoming_order.is_fully_filled() ? OrderStatus::FULLY_FILLED : OrderStatus::PARTIALLY_FILLED;
        order_book.add_order(incoming_order);
        publish_order_event(incoming_order.status, incoming_order);

        if (incoming_order.side == OrderSide::BUY) {
            publish_best_update(OrderSide::BUY);
        } else {
            publish_best_update(OrderSide::SELL);
        }
    } else if (incoming_order.is_fully_filled()) {
        incoming_order.status = OrderStatus::FULLY_FILLED;
        publish_order_event(OrderStatus::FULLY_FILLED, incoming_order);
    } else if (incoming_order.remaining() == incoming_order.quantity) {
        incoming_order.status = OrderStatus::REJECTED;
        publish_order_event(OrderStatus::REJECTED, incoming_order);
    }
}

void MatchingEngine::match_order(Order& incoming_order) {
    if (incoming_order.side == OrderSide::BUY) {
        match_against_ask(incoming_order);
    } else {
        match_against_bid(incoming_order);
    }
}

void MatchingEngine::match_against_ask(Order& incoming_order) {
    auto asks = order_book.get_ask_levels();

    for (auto& ask_order : asks) {
        if (incoming_order.remaining() == 0) break;

        auto best_ask = order_book.get_best_ask();
        if (!best_ask) break;

        if (incoming_order.price < best_ask->price && incoming_order.type == OrderType::LIMIT) {
            break;
        }

        auto ask_ptr = order_book.get_order(best_ask->id);
        if (!ask_ptr) continue;

        Quantity match_qty = std::min(incoming_order.remaining(), ask_ptr->remaining());

        incoming_order.filled_quantity += match_qty;
        ask_ptr->filled_quantity += match_qty;

        Trade trade;
        trade.id = generate_trade_id();
        trade.buy_order_id = incoming_order.id;
        trade.sell_order_id = ask_ptr->id;
        trade.price = ask_ptr->price;
        trade.quantity = match_qty;
        trade.timestamp = get_timestamp();

        trades.push_back(trade);
        publish_trade_event(trade);

        if (ask_ptr->is_fully_filled()) {
            ask_ptr->status = OrderStatus::FULLY_FILLED;
            publish_order_event(OrderStatus::FULLY_FILLED, *ask_ptr);
            order_book.remove_order(ask_ptr->id);
            publish_best_update(OrderSide::SELL);
        } else {
            ask_ptr->status = OrderStatus::PARTIALLY_FILLED;
            publish_order_event(OrderStatus::PARTIALLY_FILLED, *ask_ptr);
        }

        if (incoming_order.is_fully_filled()) {
            incoming_order.status = OrderStatus::FULLY_FILLED;
            publish_order_event(OrderStatus::FULLY_FILLED, incoming_order);
            break;
        }
    }
}

void MatchingEngine::match_against_bid(Order& incoming_order) {
    auto bids = order_book.get_bid_levels();

    for (auto& bid_order : bids) {
        if (incoming_order.remaining() == 0) break;

        auto best_bid = order_book.get_best_bid();
        if (!best_bid) break;

        if (incoming_order.price > best_bid->price && incoming_order.type == OrderType::LIMIT) {
            break;
        }

        auto bid_ptr = order_book.get_order(best_bid->id);
        if (!bid_ptr) continue;

        Quantity match_qty = std::min(incoming_order.remaining(), bid_ptr->remaining());

        incoming_order.filled_quantity += match_qty;
        bid_ptr->filled_quantity += match_qty;

        Trade trade;
        trade.id = generate_trade_id();
        trade.buy_order_id = bid_ptr->id;
        trade.sell_order_id = incoming_order.id;
        trade.price = bid_ptr->price;
        trade.quantity = match_qty;
        trade.timestamp = get_timestamp();

        trades.push_back(trade);
        publish_trade_event(trade);

        if (bid_ptr->is_fully_filled()) {
            bid_ptr->status = OrderStatus::FULLY_FILLED;
            publish_order_event(OrderStatus::FULLY_FILLED, *bid_ptr);
            order_book.remove_order(bid_ptr->id);
            publish_best_update(OrderSide::BUY);
        } else {
            bid_ptr->status = OrderStatus::PARTIALLY_FILLED;
            publish_order_event(OrderStatus::PARTIALLY_FILLED, *bid_ptr);
        }

        if (incoming_order.is_fully_filled()) {
            incoming_order.status = OrderStatus::FULLY_FILLED;
            publish_order_event(OrderStatus::FULLY_FILLED, incoming_order);
            break;
        }
    }
}

void MatchingEngine::cancel_order(OrderId order_id) {
    auto order = order_book.get_order(order_id);
    if (order) {
        order->status = OrderStatus::CANCELLED;
        publish_order_event(OrderStatus::CANCELLED, *order);
        order_book.remove_order(order_id);

        if (order->side == OrderSide::BUY) {
            publish_best_update(OrderSide::BUY);
        } else {
            publish_best_update(OrderSide::SELL);
        }
    }
}

const std::vector<MarketEvent>& MatchingEngine::get_events() const {
    return events;
}

void MatchingEngine::clear_events() {
    events.clear();
}

OrderBook& MatchingEngine::get_order_book() {
    return order_book;
}

const OrderBook& MatchingEngine::get_order_book() const {
    return order_book;
}

std::vector<Trade> MatchingEngine::get_trades() const {
    return trades;
}

void MatchingEngine::set_event_callback(EventCallback callback) {
    event_callback = callback;
}

void MatchingEngine::add_event(EventType type, const std::string& data) {
    MarketEvent event(type, get_timestamp(), data);
    events.push_back(event);
    if (event_callback) {
        event_callback(event);
    }
}

void MatchingEngine::publish_order_event(OrderStatus status, const Order& order) {
    EventType event_type;
    switch (status) {
        case OrderStatus::FULLY_FILLED:
            event_type = EventType::ORDER_FULLY_FILLED;
            break;
        case OrderStatus::PARTIALLY_FILLED:
            event_type = EventType::ORDER_PARTIALLY_FILLED;
            break;
        case OrderStatus::REJECTED:
            event_type = EventType::ORDER_REJECTED;
            break;
        case OrderStatus::CANCELLED:
            event_type = EventType::ORDER_REJECTED;
            break;
        default:
            event_type = EventType::ORDER_ACCEPTED;
    }

    std::ostringstream oss;
    oss << "OrderId=" << order.id << " Side=" << (order.side == OrderSide::BUY ? "BUY" : "SELL")
        << " Quantity=" << order.quantity << " Filled=" << order.filled_quantity
        << " Price=" << order.price;

    add_event(event_type, oss.str());
}

void MatchingEngine::publish_trade_event(const Trade& trade) {
    std::ostringstream oss;
    oss << "TradeId=" << trade.id << " BuyOrderId=" << trade.buy_order_id
        << " SellOrderId=" << trade.sell_order_id << " Price=" << trade.price
        << " Quantity=" << trade.quantity;

    add_event(EventType::TRADE_EXECUTED, oss.str());
}

void MatchingEngine::publish_best_update(OrderSide side) {
    std::ostringstream oss;
    if (side == OrderSide::BUY) {
        auto best_bid = order_book.get_best_bid();
        if (best_bid) {
            oss << "BestBid Price=" << best_bid->price << " Quantity=" << best_bid->remaining();
        } else {
            oss << "BestBid EMPTY";
        }
        add_event(EventType::BEST_BID_UPDATED, oss.str());
    } else {
        auto best_ask = order_book.get_best_ask();
        if (best_ask) {
            oss << "BestAsk Price=" << best_ask->price << " Quantity=" << best_ask->remaining();
        } else {
            oss << "BestAsk EMPTY";
        }
        add_event(EventType::BEST_ASK_UPDATED, oss.str());
    }
}
