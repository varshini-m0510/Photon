# Order Matching Engine - Examples & Use Cases

## Quick Start Examples

### Example 1: Simple Full Match

**Scenario**: Two traders want to execute at the same price

```
Step 1: Trader A posts a sell limit order
  - Price: 100
  - Quantity: 100

Step 2: Trader B submits a matching buy order
  - Price: 100
  - Quantity: 100

Result:
  - Trade executed: 100 shares at price 100
  - Both orders fully filled
  - Order book: empty
```

### Example 2: Partial Fill with Book Placement

**Scenario**: Large incoming order partially fills and rests

```
Step 1: Sell orders on the book
  - 50 shares at 100
  - 100 shares at 101
  - 75 shares at 102

Step 2: Large buy order arrives
  - Price: 105 (or higher)
  - Quantity: 200

Execution sequence:
  1. Buy 50 shares at 100 (from first seller)
  2. Buy 100 shares at 101 (from second seller)
  3. Remaining 50 shares placed on book at price 105

Result:
  - 2 trades executed
  - Remaining buy order in book at 105 for 50 qty
```

### Example 3: Price-Time Priority (FIFO)

**Scenario**: Multiple orders at same price, earliest executed first

```
Step 1: Build supply at price 100
  - 10:00 - Sell 100 shares
  - 10:01 - Sell 100 shares
  - 10:02 - Sell 100 shares

Step 2: Market buy arrives at 10:03
  - Quantity: 250

Execution (respects time priority):
  1. Buy from 10:00 seller: 100 shares
  2. Buy from 10:01 seller: 100 shares
  3. Buy from 10:02 seller: 50 shares
  4. Remaining 50 shares: placed on bid at best available price

Why this matters:
  - Fair execution order
  - Prevents front-running
  - Ensures consistency with market expectations
```

## Advanced Examples

### Example 4: Multiple Price Levels

**Order Book State**:
```
SELL SIDE (Lowest Price First)  |  BID-ASK SPREAD  |  BUY SIDE (Highest Price First)
Price  Qty                       |                  |  Price  Qty
105    200                       |                  |
106    150                       |                  |
107    100                       |    Spread: 2    |
-                                |                  |  98     75
-                                |                  |  99     100
-                                |                  |  100    50
-                                |                  |  101    75
```

### Example 5: Market vs Limit Orders

**Market Order Behavior**:
```
Current book best ask: 100
Market buy order arrives for 250 qty

Execution:
  - Matches ALL available liquidity
  - Executes at multiple price levels if necessary
  - 100 shares at 100
  - 150 shares at 101
  - 100 shares at 102 (crosses spreads)

Partial fills across entire book
```

**Limit Order Behavior**:
```
Same book, but limit buy at 101 for 250 qty

Execution:
  - Matches only up to 101
  - 100 shares at 100
  - 150 shares at 101
  - Stop matching (limit price 101 reached)
  - Remaining 0 shares (all matched!)
  - No order placed on book
```

### Example 6: Order Cancellation

```
Step 1: Submit buy limit order
  - OrderId: 42
  - Price: 99
  - Quantity: 500

Step 2: Order is in book (not matched)

Step 3: Cancel OrderId 42
  - Order removed from book
  - Event: ORDER_CANCELLED published

Step 4: New order placed at 100 (different from cancelled order)
```

## Real-World Trading Scenarios

### Scenario A: Stock Market Open

**Morning**: Small volume at opening prices

```
Buy orders:
  - 100 @ 99.50
  - 200 @ 99.40
  - 150 @ 99.30

Sell orders:
  - 100 @ 100.10
  - 250 @ 100.20
  - 200 @ 100.30

Spread: 60 cents
Action: Market buys arrive
  → Fill from best ask (100.10)
  → Follow price upward as needed
```

### Scenario B: Large Block Trade

```
Institutional trader wants to buy 10,000 shares

Book depth (limited liquidity):
  - 500 @ 100.00
  - 500 @ 100.10
  - 500 @ 100.20
  - 500 @ 100.30
  - ... (continues upward)

Market order for 10,000 shares:
  - Sweeps entire book
  - Average execution price: 100.45
  - Execution: 20 fills across 20 price levels
```

### Scenario C: Mean Reversion Trade

```
Algorithm strategy: Buy on dips, sell on rallies

1. Stock drops to 95 (below 20-day avg of 100)
2. Algorithm places buy limit @ 95.50 for 5,000 shares
3. Market moves down, order partially fills at 95.20 (500 shares)
4. Stock rebounds to 98, algorithm places sell limit @ 98.00 for 5,000 shares
5. Stock rallies, order fully fills at 98.00

Trades executed:
  - BUY:  500 @ 95.20
  - SELL: 5000 @ 98.00
  - Remaining: Still holding 4,500 shares
```

## Event Stream Examples

### Example Event Sequence: Order Submission & Matching

```
[T:1]   ORDER_ACCEPTED | SellOrderId=1 Price=100 Qty=100
[T:2]   BEST_ASK_UPDATED | Price=100 Qty=100
[T:3]   ORDER_ACCEPTED | BuyOrderId=2 Price=100 Qty=100
[T:4]   TRADE_EXECUTED | TradeId=1 Price=100 Qty=100
[T:5]   ORDER_FULLY_FILLED | SellOrderId=1
[T:6]   BEST_ASK_UPDATED | EMPTY
[T:7]   ORDER_FULLY_FILLED | BuyOrderId=2
[T:8]   BEST_BID_UPDATED | EMPTY
```

### Example Event Sequence: Large Order Across Multiple Levels

```
[T:1]   ORDER_ACCEPTED | BuyOrderId=100 Price=105 Qty=500

[T:2]   TRADE_EXECUTED | TradeId=1 Price=100 Qty=100
[T:3]   ORDER_FULLY_FILLED | SellOrderId=10
[T:4]   BEST_ASK_UPDATED | Price=101 Qty=150

[T:5]   TRADE_EXECUTED | TradeId=2 Price=101 Qty=150
[T:6]   ORDER_FULLY_FILLED | SellOrderId=11
[T:7]   BEST_ASK_UPDATED | Price=102 Qty=100

[T:8]   TRADE_EXECUTED | TradeId=3 Price=102 Qty=100
[T:9]   ORDER_FULLY_FILLED | SellOrderId=12
[T:10]  BEST_ASK_UPDATED | Price=103 Qty=200

[T:11]  TRADE_EXECUTED | TradeId=4 Price=103 Qty=50
[T:12]  ORDER_PARTIALLY_FILLED | SellOrderId=13 Filled=50 Remaining=150

[T:13]  ORDER_PARTIALLY_FILLED | BuyOrderId=100 Filled=400 Remaining=100
[T:14]  ORDER_PLACED_IN_BOOK | BuyOrderId=100 Price=105 Qty=100
[T:15]  BEST_BID_UPDATED | Price=105 Qty=100
```

## Determinism Example

### Replay Property

Given this exact sequence of orders:

```
1. SELL limit @ 100 for 100
2. SELL limit @ 101 for 100
3. BUY limit @ 102 for 250
```

**Execution 1**:
- Trade 1: Buy 100 @ 100
- Trade 2: Buy 100 @ 101
- Remaining 50 buy order placed @ 102

**Execution 2** (replay same orders):
- Trade 1: Buy 100 @ 100
- Trade 2: Buy 100 @ 101
- Remaining 50 buy order placed @ 102

**Guaranteed identical results** enables:
- Audit trail verification
- Dispute resolution
- Regulatory compliance
- Backtesting accuracy
```

## Testing Patterns

### Pattern 1: Price Priority Verification

```cpp
// Submit sells at different prices
engine.submit_order(SELL, 102, 100);
engine.submit_order(SELL, 101, 100);
engine.submit_order(SELL, 100, 100);

// Buy should match best ask (100) first
engine.submit_order(BUY, 105, 300);

// Verify trades executed in price order
assert(trades[0].price == 100);  // Best ask
assert(trades[1].price == 101);
assert(trades[2].price == 102);
```

### Pattern 2: Time Priority Verification (FIFO)

```cpp
// Submit sells at same price, different times
OrderId id1 = engine.submit_order(SELL, 100, 100);  // First
OrderId id2 = engine.submit_order(SELL, 100, 100);  // Second
OrderId id3 = engine.submit_order(SELL, 100, 100);  // Third

// Buy should match in FIFO order
engine.submit_order(BUY, 100, 300);

// Verify FIFO execution
assert(trades[0].sell_order_id == id1);  // First seller matched
assert(trades[1].sell_order_id == id2);  // Second seller matched
assert(trades[2].sell_order_id == id3);  // Third seller matched
```

### Pattern 3: Partial Fill Verification

```cpp
engine.submit_order(SELL, 100, 100);

// Larger buy order
OrderId buy_id = engine.submit_order(BUY, 100, 250);

auto buy_order = engine.get_order_book().get_order(buy_id);
assert(buy_order.remaining() == 150);  // Partial fill
assert(buy_order.status == PARTIALLY_FILLED);
assert(book.has_order(buy_id));        // Still in book
```

## Performance Considerations

### Optimization Example 1: Large Order Book

```
Book with 1000 price levels:
- 500 bid levels
- 500 ask levels
- 10,000 orders total

Incoming market buy for 100,000 shares:
- Matching time: O(m log n) where m = matches, n = price levels
- Typical execution: <1ms with C++20 optimizations
- Memory: ~10MB for order book
```

### Optimization Example 2: High-Frequency Trading

```
1000 orders per second:
- Submission + matching: 1ms latency
- Memory: Stable at 50-100MB
- CPU: Single core can handle 10,000 orders/sec
- Bottleneck: I/O, not matching logic
```

## Extension Examples

### Extension 1: Order Cancellation

```
engine.submit_order(BUY, 100, 500);    // OrderId = 42
... later ...
engine.cancel_order(42);                // Event: ORDER_CANCELLED

// Order removed from book, no execution
```

### Extension 2: Iceberg Order Simulation

```
// Could be built on top of matching engine:
// Post 100 shares visible, cancel & repost as previous fills
// Creates illusion of large order without showing full depth
```

### Extension 3: Stop-Loss Order

```
// Could be built on top:
// Monitor trade price, trigger sell when price drops below threshold
// Example: Buy 1000 @ 100, set stop at 95, sell if price reaches 95
```

## Debugging Examples

### Finding the Best Bid

```cpp
auto best_bid = engine.get_order_book().get_best_bid();
if (best_bid) {
    cout << "Best Bid: Price=" << best_bid->price
         << " Qty=" << best_bid->remaining()
         << " OrderId=" << best_bid->id << endl;
} else {
    cout << "No bids in book" << endl;
}
```

### Tracing Trades

```cpp
auto trades = engine.get_trades();
for (const auto& trade : trades) {
    cout << "Trade " << trade.id << ": "
         << "Buy(OrderId=" << trade.buy_order_id << ") from "
         << "Sell(OrderId=" << trade.sell_order_id << ") at "
         << trade.price << " for " << trade.quantity << " shares" << endl;
}
```

### Monitoring Events

```cpp
auto events = engine.get_events();
for (const auto& event : events) {
    // Can filter by event type
    if (event.type == EventType::TRADE_EXECUTED) {
        cout << "TRADE: " << event.data << endl;
    }
}
```
