# Order Matching Engine

A deterministic, high-performance **Central Limit Order Book (CLOB)** matching engine implemented in C++. This engine is the core component of an electronic trading system responsible for matching buy and sell orders according to price-time priority rules.

## Features

### Core Functionality
- **Order Intake & Validation**: Accepts and validates market and limit orders
- **Limit Order Book Management**: Maintains separate bid and ask books with efficient data structures
- **Price-Time Priority Enforcement**: Guarantees best price execution with FIFO at each price level
- **Full and Partial Matches**: Correctly handles orders that match across multiple price levels
- **Deterministic Execution**: Given the same sequence of inputs, produces identical outputs
- **Market Data Events**: Publishes order and trade events in real-time

### Order Types
- **Market Orders**: Execute immediately at best available prices
- **Limit Orders**: Execute only at specified price or better, remain in the book if unmatched

### Order Management
- Submit new orders
- Cancel existing orders
- Query order book state
- View executed trades
- Track market events

## Architecture

### Project Structure

```
├── include/
│   ├── types.h              # Core type definitions
│   ├── order_book.h         # Order book interface
│   └── matching_engine.h    # Matching engine interface
├── src/
│   ├── main.cpp             # Interactive CLI
│   ├── order_book.cpp       # Order book implementation
│   └── matching_engine.cpp  # Matching engine implementation
├── tests/
│   └── test_matching_engine.cpp  # Comprehensive test suite
├── build.sh                 # Build script
└── README.md
```

### Core Components

#### 1. **Order Book** (`order_book.h/cpp`)
Maintains two separate price-time priority queues:
- **Bid Book**: Buy orders sorted by highest price first, then earliest timestamp
- **Ask Book**: Sell orders sorted by lowest price first, then earliest timestamp

Data structures:
- `std::map<Price, std::deque<Order>>` for efficient price level management
- `std::map<OrderId, Order>` for fast order lookups

#### 2. **Matching Engine** (`matching_engine.h/cpp`)
Orchestrates the entire matching process:
- **Order Validation**: Ensures orders meet market rules
- **Order Processing**: Routes orders to matching logic
- **Matching Logic**: Executes price-time priority matching
- **Event Publishing**: Generates market data events
- **Trade Recording**: Maintains trade history

Key algorithms:
- `match_order()`: Initiates matching for incoming order
- `match_against_ask()`: Matches buy orders against sell book
- `match_against_bid()`: Matches sell orders against buy book

#### 3. **Event System** (`EventType`, `MarketEvent`)
Publishes real-time market data:
- Order accepted/rejected
- Order partially/fully filled
- Trade executed
- Best bid/ask updated

## Building

### Prerequisites
- C++ compiler supporting C++20 (g++, clang)
- No external dependencies required

### Build Instructions

```bash
# Make build script executable
chmod +x build.sh

# Build the project
./build.sh

# Run the matching engine
./build/matching_engine

# Run tests
./build/test_matching_engine
```

## Usage

### Running the Interactive CLI

```bash
./build/matching_engine
```

The CLI provides a menu-driven interface:

```
=== Order Matching Engine ===
1. Submit Buy Limit Order
2. Submit Sell Limit Order
3. Submit Market Buy Order
4. Submit Market Sell Order
5. Cancel Order
6. View Order Book
7. View Trades
8. View Events
9. Run Test Scenario
0. Exit
```

### Example Scenario

```
1. Submit sell order: Price=100, Quantity=100
2. Submit buy order: Price=100, Quantity=100
   → Generates 1 trade at price 100, quantity 100
   → Both orders fully filled
   → Order book empty

3. Submit sell orders at prices 100, 101, 102
4. Submit buy order at price 102 for 250 qty
   → Partially matches at all three levels
   → Best prices executed first (100, 101, 102)
   → Remaining quantity stays in book
```

## Core Matching Rules

### Price-Time Priority
1. **Better Price Executes First**: A buy order at price 101 executes before a buy order at price 100 when both can match against a sell at 100.
2. **Earlier Timestamp Executes First**: At the same price level, the first order placed executes before later orders (FIFO).

### Matching Process
1. Incoming order checks the opposite side's book
2. Iterate through price levels in priority order
3. For each price level, execute trades with resting orders FIFO
4. Continue until incoming order is fully filled or no matches possible

### Trade Execution Price
- **Always determined by the resting order's price**
- Ensures fairness and predictability
- Example: Resting sell at 100, incoming buy at 105 → Trade at 100

## Determinism & Auditability

The engine is fully deterministic:
- Same input sequence → Identical output sequence
- Enables:
  - Backtesting with guaranteed reproducibility
  - Dispute resolution with replay capability
  - Regulatory audit trails

## Test Suite

Comprehensive test coverage (37 tests, all passing):

### Validation Tests
- Order validation (price, quantity)
- Invalid order rejection

### Matching Tests
- Full order matches
- Partial order matches
- Multiple price level matching

### Priority Tests
- Price priority enforcement
- Time priority enforcement (FIFO)
- Best bid/ask tracking

### Edge Cases
- Empty order books
- Non-crossing orders
- Market order handling
- Order cancellation
- Deterministic execution verification
- Event generation

Run tests:
```bash
./build/test_matching_engine
```

## Performance Characteristics

### Time Complexity
- Order submission: O(log n) where n = number of price levels
- Order matching: O(m log n) where m = number of matches
- Order book lookup: O(1)

### Space Complexity
- Order storage: O(n) where n = total orders in book

### Optimization Strategies
- Efficient price level management with std::map
- FIFO execution with std::deque
- Fast order lookup with OrderId index

## Data Structures

### Order
```cpp
struct Order {
    OrderId id;
    OrderType type;          // MARKET or LIMIT
    OrderSide side;          // BUY or SELL
    Price price;
    Quantity quantity;
    Quantity filled_quantity;
    Timestamp timestamp;
    OrderStatus status;
};
```

### Trade
```cpp
struct Trade {
    TradeId id;
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
    Timestamp timestamp;
};
```

### MarketEvent
```cpp
struct MarketEvent {
    EventType type;          // ORDER_*, TRADE_*, BEST_*
    Timestamp timestamp;
    std::string data;        // Event details
};
```

## Real-World Applications

This matching engine can serve as the foundation for:

1. **Cryptocurrency Exchanges**: DEX or CEX core matching
2. **Stock Trading Platforms**: Equity market microstructure
3. **Commodity Markets**: Futures and options matching
4. **Research Systems**: Market microstructure analysis
5. **Backtesting Frameworks**: Historical trade replay

## Key Design Decisions

### Single-Threaded
- Ensures strict determinism
- Prevents race conditions
- Simplifies auditability
- Can be extended with message queue for concurrent processing

### In-Memory Order Book
- Maximizes performance
- Suitable for matching latency-sensitive trades
- Can be persisted to database for audit trails

### Event-Driven Architecture
- Decouples matching logic from consumers
- Enables real-time market data distribution
- Supports downstream analytics and risk systems

### Price-Time Priority
- Standard market fairness rule
- Prevents front-running
- Ensures regulatory compliance

## Future Enhancements

1. **Multi-Instrument Support**: Handle multiple trading pairs
2. **Circuit Breakers**: Pause trading on extreme price movements
3. **Order Types**: Stop-loss, iceberg, pegged orders
4. **Persistence**: Supabase integration for trade history
5. **Distributed Architecture**: Multi-thread matching with message queues
6. **Advanced Analytics**: Real-time market depth, VWAP calculations
7. **REST API**: HTTP interface for order submission
8. **WebSocket Feed**: Real-time market data streaming

## Regulatory Compliance

The engine implements key compliance requirements:
- **Fair Execution**: Price-time priority prevents preferential treatment
- **Auditability**: Deterministic execution enables dispute resolution
- **Transparency**: Event log provides complete trade history
- **Non-Repudiation**: Immutable trade records with timestamps

## License

This is an educational project demonstrating core exchange technology.

## Summary

This Order Matching Engine demonstrates:
- **Market Microstructure**: Price-time priority matching
- **Algorithmic Design**: Efficient order book data structures
- **System Design**: Deterministic, event-driven architecture
- **Financial Systems**: Real-world trading logic
- **Software Engineering**: Modular, testable C++ code

Perfect for learning electronic trading system design or building production trading infrastructure.
