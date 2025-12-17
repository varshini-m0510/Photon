#include "matching_engine.h"
#include <cassert>
#include <iostream>

int test_count = 0;
int passed = 0;

void assert_equal(const char* test_name, bool condition) {
    test_count++;
    if (condition) {
        passed++;
        std::cout << "[PASS] " << test_name << std::endl;
    } else {
        std::cout << "[FAIL] " << test_name << std::endl;
    }
}

void test_order_validation() {
    MatchingEngine engine;
    OrderId id;

    id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 0, 100);
    assert_equal("Reject limit order with zero price", id == 0);

    id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 0);
    assert_equal("Reject order with zero quantity", id == 0);

    id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);
    assert_equal("Accept valid limit order", id > 0);
}

void test_full_match() {
    MatchingEngine engine;

    OrderId sell_id = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);
    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);

    auto trades = engine.get_trades();
    assert_equal("Full match creates exactly one trade", trades.size() == 1);

    if (trades.size() > 0) {
        assert_equal("Trade price equals resting order price", trades[0].price == 100);
        assert_equal("Trade quantity is correct", trades[0].quantity == 100);
    }

    auto& book = engine.get_order_book();
    assert_equal("Order book is empty after full match", !book.has_orders());
}

void test_partial_match() {
    MatchingEngine engine;

    OrderId sell_id = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);
    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 150);

    auto trades = engine.get_trades();
    assert_equal("Partial match creates one trade", trades.size() == 1);

    if (trades.size() > 0) {
        assert_equal("Trade quantity matches resting order quantity", trades[0].quantity == 100);
    }

    auto buy_order = engine.get_order_book().get_order(buy_id);
    assert_equal("Incoming order remains in book", buy_order.has_value());
    if (buy_order) {
        assert_equal("Incoming order has correct remaining quantity", buy_order->remaining() == 50);
    }
}

void test_price_priority() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 102, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);

    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 102, 100);

    auto trades = engine.get_trades();
    assert_equal("Best ask is matched first", trades.size() == 1 && trades[0].price == 100);
}

void test_time_priority() {
    MatchingEngine engine;

    OrderId sell1 = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 50);
    OrderId sell2 = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 50);
    OrderId sell3 = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 50);

    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 150);

    auto trades = engine.get_trades();
    assert_equal("Earlier orders matched first (FIFO)", trades.size() == 3 && trades[0].sell_order_id == sell1);

    if (trades.size() >= 2) {
        assert_equal("Second order matched after first", trades[1].sell_order_id == sell2);
    }
    if (trades.size() >= 3) {
        assert_equal("Third order matched after second", trades[2].sell_order_id == sell3);
    }
}

void test_buy_sell_book_separation() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 99, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 100);

    auto trades = engine.get_trades();
    assert_equal("Non-crossing orders do not match", trades.size() == 0);

    auto& book = engine.get_order_book();
    assert_equal("Both orders remain in book", book.get_bid_count() == 1 && book.get_ask_count() == 1);
}

void test_market_order_matching() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 100);

    OrderId market_buy = engine.submit_order(OrderType::MARKET, OrderSide::BUY, 0, 150);

    auto trades = engine.get_trades();
    assert_equal("Market order matches available liquidity", trades.size() == 2);

    if (trades.size() >= 2) {
        assert_equal("Market buy matches at best ask price", trades[0].price == 100);
    }
}

void test_no_price_improvement() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);

    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 98, 100);

    auto trades = engine.get_trades();
    assert_equal("Buy order below best ask does not match", trades.size() == 0);

    auto buy_order = engine.get_order_book().get_order(buy_id);
    assert_equal("Buy order is added to book", buy_order.has_value());
}

void test_cancel_order() {
    MatchingEngine engine;

    OrderId order_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);
    auto before = engine.get_order_book().get_order(order_id);
    assert_equal("Order exists before cancellation", before.has_value());

    engine.cancel_order(order_id);
    auto after = engine.get_order_book().get_order(order_id);
    assert_equal("Order removed after cancellation", !after.has_value());
}

void test_multiple_levels_matching() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 50);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 75);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 102, 100);

    OrderId buy_id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 102, 200);

    auto trades = engine.get_trades();
    assert_equal("Multiple price levels matched", trades.size() == 3);

    Quantity total_matched = 0;
    for (const auto& trade : trades) {
        total_matched += trade.quantity;
    }
    assert_equal("Total matched quantity is correct", total_matched == 200);
}

void test_order_id_uniqueness() {
    MatchingEngine engine;

    OrderId id1 = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);
    OrderId id2 = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);

    assert_equal("Each order gets unique ID", id1 != id2 && id1 > 0 && id2 > 0);
}

void test_best_bid_ask_tracking() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 98, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 99, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);

    auto best_bid = engine.get_order_book().get_best_bid();
    assert_equal("Best bid is highest buy price", best_bid.has_value() && best_bid->price == 100);

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 102, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 103, 100);

    auto best_ask = engine.get_order_book().get_best_ask();
    assert_equal("Best ask is lowest sell price", best_ask.has_value() && best_ask->price == 101);
}

void test_deterministic_execution() {
    MatchingEngine engine1, engine2;

    for (int i = 0; i < 10; i++) {
        engine1.submit_order(OrderType::LIMIT, OrderSide::SELL, 100 + i, 100);
        engine2.submit_order(OrderType::LIMIT, OrderSide::SELL, 100 + i, 100);
    }

    OrderId id1 = engine1.submit_order(OrderType::LIMIT, OrderSide::BUY, 110, 300);
    OrderId id2 = engine2.submit_order(OrderType::LIMIT, OrderSide::BUY, 110, 300);

    auto trades1 = engine1.get_trades();
    auto trades2 = engine2.get_trades();

    assert_equal("Same inputs produce same trade count", trades1.size() == trades2.size());

    for (size_t i = 0; i < trades1.size() && i < trades2.size(); i++) {
        assert_equal("Trade prices are identical", trades1[i].price == trades2[i].price);
        assert_equal("Trade quantities are identical", trades1[i].quantity == trades2[i].quantity);
    }
}

void test_event_generation() {
    MatchingEngine engine;

    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 100);

    auto events = engine.get_events();
    assert_equal("Events are generated during matching", events.size() > 0);

    bool trade_event_found = false;
    for (const auto& event : events) {
        if (event.type == EventType::TRADE_EXECUTED) {
            trade_event_found = true;
            break;
        }
    }
    assert_equal("Trade event is published", trade_event_found);
}

int main() {
    std::cout << "\n=== Order Matching Engine Tests ===" << std::endl;
    std::cout << "==================================\n" << std::endl;

    test_order_validation();
    test_full_match();
    test_partial_match();
    test_price_priority();
    test_time_priority();
    test_buy_sell_book_separation();
    test_market_order_matching();
    test_no_price_improvement();
    test_cancel_order();
    test_multiple_levels_matching();
    test_order_id_uniqueness();
    test_best_bid_ask_tracking();
    test_deterministic_execution();
    test_event_generation();

    std::cout << "\n==================================";
    std::cout << "\nTests: " << passed << "/" << test_count << " passed" << std::endl;

    return (passed == test_count) ? 0 : 1;
}
