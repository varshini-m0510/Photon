#include "matching_engine.h"
#include <iostream>
#include <iomanip>

void print_menu() {
    std::cout << "\n=== Order Matching Engine ===" << std::endl;
    std::cout << "1. Submit Buy Limit Order" << std::endl;
    std::cout << "2. Submit Sell Limit Order" << std::endl;
    std::cout << "3. Submit Market Buy Order" << std::endl;
    std::cout << "4. Submit Market Sell Order" << std::endl;
    std::cout << "5. Cancel Order" << std::endl;
    std::cout << "6. View Order Book" << std::endl;
    std::cout << "7. View Trades" << std::endl;
    std::cout << "8. View Events" << std::endl;
    std::cout << "9. Run Test Scenario" << std::endl;
    std::cout << "0. Exit" << std::endl;
    std::cout << ">> ";
}

void print_order_book(const MatchingEngine& engine) {
    const auto& book = engine.get_order_book();
    std::cout << "\n=== Order Book ===" << std::endl;

    auto best_ask = book.get_best_ask();
    auto best_bid = book.get_best_bid();

    std::cout << "\nAsks (Sell Side - Lowest First):" << std::endl;
    auto asks = book.get_ask_levels();
    if (asks.empty()) {
        std::cout << "  (empty)" << std::endl;
    } else {
        for (const auto& order : asks) {
            std::cout << "  Price: " << order.price << " | Qty: " << order.quantity
                      << " | Filled: " << order.filled_quantity << " | Remaining: " << order.remaining()
                      << " | OrderId: " << order.id << std::endl;
        }
    }

    std::cout << "\nSpread" << std::endl;

    std::cout << "\nBids (Buy Side - Highest First):" << std::endl;
    auto bids = book.get_bid_levels();
    if (bids.empty()) {
        std::cout << "  (empty)" << std::endl;
    } else {
        for (const auto& order : bids) {
            std::cout << "  Price: " << order.price << " | Qty: " << order.quantity
                      << " | Filled: " << order.filled_quantity << " | Remaining: " << order.remaining()
                      << " | OrderId: " << order.id << std::endl;
        }
    }

    std::cout << "\nOrder Counts: Bids=" << book.get_bid_count() << " | Asks=" << book.get_ask_count() << std::endl;
}

void print_trades(const MatchingEngine& engine) {
    const auto& trades = engine.get_trades();
    std::cout << "\n=== Trades ===" << std::endl;
    if (trades.empty()) {
        std::cout << "No trades executed yet" << std::endl;
        return;
    }
    for (const auto& trade : trades) {
        std::cout << "TradeId: " << trade.id << " | BuyOrdId: " << trade.buy_order_id
                  << " | SellOrdId: " << trade.sell_order_id << " | Price: " << trade.price
                  << " | Qty: " << trade.quantity << " | TS: " << trade.timestamp << std::endl;
    }
}

void print_events(const MatchingEngine& engine) {
    const auto& events = engine.get_events();
    std::cout << "\n=== Market Events ===" << std::endl;
    if (events.empty()) {
        std::cout << "No events" << std::endl;
        return;
    }
    for (const auto& event : events) {
        std::string event_type;
        switch (event.type) {
            case EventType::ORDER_ACCEPTED: event_type = "ORDER_ACCEPTED"; break;
            case EventType::ORDER_REJECTED: event_type = "ORDER_REJECTED"; break;
            case EventType::ORDER_PARTIALLY_FILLED: event_type = "ORDER_PARTIALLY_FILLED"; break;
            case EventType::ORDER_FULLY_FILLED: event_type = "ORDER_FULLY_FILLED"; break;
            case EventType::TRADE_EXECUTED: event_type = "TRADE_EXECUTED"; break;
            case EventType::BEST_BID_UPDATED: event_type = "BEST_BID_UPDATED"; break;
            case EventType::BEST_ASK_UPDATED: event_type = "BEST_ASK_UPDATED"; break;
        }
        std::cout << "[TS:" << event.timestamp << "] " << event_type << " | " << event.data << std::endl;
    }
}

void run_test_scenario(MatchingEngine& engine) {
    std::cout << "\n=== Running Test Scenario ===" << std::endl;

    std::cout << "\n1. Submit sell orders at prices 100, 101, 102" << std::endl;
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 100, 100);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 101, 150);
    engine.submit_order(OrderType::LIMIT, OrderSide::SELL, 102, 200);

    std::cout << "\n2. Submit buy limit order at 100 for 250 qty (should partially match)" << std::endl;
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 100, 250);

    std::cout << "\n3. Add more buy orders" << std::endl;
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 99, 50);
    engine.submit_order(OrderType::LIMIT, OrderSide::BUY, 98, 75);

    print_order_book(engine);
    print_trades(engine);
    print_events(engine);
}

int main() {
    MatchingEngine engine;

    std::cout << "Order Matching Engine - Interactive CLI" << std::endl;
    std::cout << "======================================" << std::endl;

    while (true) {
        print_menu();

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cout << "Invalid input" << std::endl;
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting..." << std::endl;
            break;
        }

        switch (choice) {
            case 1: {
                Price price;
                Quantity qty;
                std::cout << "Price: ";
                std::cin >> price;
                std::cout << "Quantity: ";
                std::cin >> qty;
                OrderId id = engine.submit_order(OrderType::LIMIT, OrderSide::BUY, price, qty);
                std::cout << "Buy order submitted with ID: " << id << std::endl;
                break;
            }
            case 2: {
                Price price;
                Quantity qty;
                std::cout << "Price: ";
                std::cin >> price;
                std::cout << "Quantity: ";
                std::cin >> qty;
                OrderId id = engine.submit_order(OrderType::LIMIT, OrderSide::SELL, price, qty);
                std::cout << "Sell order submitted with ID: " << id << std::endl;
                break;
            }
            case 3: {
                Quantity qty;
                std::cout << "Quantity: ";
                std::cin >> qty;
                OrderId id = engine.submit_order(OrderType::MARKET, OrderSide::BUY, 0, qty);
                std::cout << "Market buy order submitted with ID: " << id << std::endl;
                break;
            }
            case 4: {
                Quantity qty;
                std::cout << "Quantity: ";
                std::cin >> qty;
                OrderId id = engine.submit_order(OrderType::MARKET, OrderSide::SELL, 0, qty);
                std::cout << "Market sell order submitted with ID: " << id << std::endl;
                break;
            }
            case 5: {
                OrderId id;
                std::cout << "Order ID: ";
                std::cin >> id;
                engine.cancel_order(id);
                std::cout << "Order cancelled" << std::endl;
                break;
            }
            case 6: {
                print_order_book(engine);
                break;
            }
            case 7: {
                print_trades(engine);
                break;
            }
            case 8: {
                print_events(engine);
                break;
            }
            case 9: {
                run_test_scenario(engine);
                break;
            }
            default:
                std::cout << "Invalid choice" << std::endl;
        }
    }

    return 0;
}
