#pragma once

#include <chrono>
#include <string>
#include <cstdint>

// Simple optional implementation for C++11/C++14 compatibility
namespace std {
    struct nullopt_t {};
    constexpr nullopt_t nullopt;

    template<typename T>
    class optional {
    private:
        union {
            T value_;
            char dummy_;
        };
        bool has_value_;

        void destroy() {
            if (has_value_) {
                value_.~T();
                has_value_ = false;
            }
        }

    public:
        optional() : has_value_(false) {}
        
        optional(nullopt_t) : has_value_(false) {}
        
        optional(const T& value) : value_(value), has_value_(true) {}
        
        optional(T&& value) : value_(std::move(value)), has_value_(true) {}

        optional(const optional& other) : has_value_(other.has_value_) {
            if (has_value_) {
                new(&value_) T(other.value_);
            }
        }

        optional(optional&& other) : has_value_(other.has_value_) {
            if (has_value_) {
                new(&value_) T(std::move(other.value_));
            }
        }

        ~optional() {
            destroy();
        }

        optional& operator=(const optional& other) {
            if (this != &other) {
                destroy();
                has_value_ = other.has_value_;
                if (has_value_) {
                    new(&value_) T(other.value_);
                }
            }
            return *this;
        }

        optional& operator=(optional&& other) {
            if (this != &other) {
                destroy();
                has_value_ = other.has_value_;
                if (has_value_) {
                    new(&value_) T(std::move(other.value_));
                }
            }
            return *this;
        }

        bool has_value() const { return has_value_; }
        explicit operator bool() const { return has_value_; }

        T& operator*() { return value_; }
        const T& operator*() const { return value_; }

        T* operator->() { return &value_; }
        const T* operator->() const { return &value_; }

        T& value() { return value_; }
        const T& value() const { return value_; }
    };
}

using OrderId = uint64_t;
using TradeId = uint64_t;
using Quantity = uint64_t;
using Price = uint64_t;
using Timestamp = uint64_t;

enum class OrderSide {
    BUY,
    SELL
};

enum class OrderType {
    MARKET,
    LIMIT
};

enum class OrderStatus {
    PENDING,
    PARTIALLY_FILLED,
    FULLY_FILLED,
    REJECTED,
    CANCELLED
};

enum class EventType {
    ORDER_ACCEPTED,
    ORDER_REJECTED,
    ORDER_PARTIALLY_FILLED,
    ORDER_FULLY_FILLED,
    TRADE_EXECUTED,
    BEST_BID_UPDATED,
    BEST_ASK_UPDATED
};

struct Order {
    OrderId id;
    OrderType type;
    OrderSide side;
    Price price;
    Quantity quantity;
    Quantity filled_quantity;
    Timestamp timestamp;
    OrderStatus status;

    Order() : id(0), type(OrderType::LIMIT), side(OrderSide::BUY),
              price(0), quantity(0), filled_quantity(0),
              timestamp(0), status(OrderStatus::PENDING) {}

    Quantity remaining() const {
        return quantity - filled_quantity;
    }

    bool is_fully_filled() const {
        return filled_quantity == quantity;
    }
};

struct Trade {
    TradeId id;
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
    Timestamp timestamp;

    Trade() : id(0), buy_order_id(0), sell_order_id(0), price(0), quantity(0), timestamp(0) {}
};

struct MarketEvent {
    EventType type;
    Timestamp timestamp;
    std::string data;

    MarketEvent(EventType et, Timestamp ts, const std::string& d)
        : type(et), timestamp(ts), data(d) {}
};
