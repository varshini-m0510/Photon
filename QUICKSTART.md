# Quick Start Guide

## Build the Project

```bash
chmod +x build.sh
./build.sh
```

The build creates two executables:
- `build/matching_engine` - Interactive CLI for testing
- `build/test_matching_engine` - Test suite (all 37 tests)

## Run Tests

```bash
./build/test_matching_engine
```

Expected output:
```
Tests: 37/37 passed
```

## Run Interactive CLI

```bash
./build/matching_engine
```

Menu options:
- **1**: Buy limit order
- **2**: Sell limit order
- **3**: Market buy order
- **4**: Market sell order
- **5**: Cancel order
- **6**: View order book
- **7**: View trades
- **8**: View market events
- **9**: Run demo scenario
- **0**: Exit

## Try Demo Scenario

```
$ ./build/matching_engine
>> 9
```

This demonstrates:
- Creating multiple sell orders at different prices
- Large buy order matching across price levels
- Partial fills and order placement
- Event generation

## Core Concepts

### Price-Time Priority
1. **Better price executes first** (best ask for sells, best bid for buys)
2. **Earliest order executes first** at the same price (FIFO)

### Order Types
- **Limit**: Execute at specified price or better, rest on book if unmatched
- **Market**: Execute immediately at best available prices

### Order States
- **PENDING**: Awaiting matching
- **PARTIALLY_FILLED**: Matched partially, resting on book
- **FULLY_FILLED**: Completely matched
- **REJECTED**: Invalid order
- **CANCELLED**: User cancelled

## Example Session

```
1. Submit sell limit: Price=100, Qty=100
2. Submit buy limit: Price=100, Qty=100
   → 1 trade executed: 100 shares at price 100
   → Order book: empty

3. Submit sell limit: Price=100, Qty=50
4. Submit sell limit: Price=101, Qty=50
5. Submit buy limit: Price=102, Qty=150
   → 2 trades: 50@100, 50@101
   → Remaining 50 buy order stays on book at price 102
```

## Key Files

| File | Purpose |
|------|---------|
| `include/types.h` | Order, Trade, Event definitions |
| `include/order_book.h` | Order book interface |
| `include/matching_engine.h` | Matching engine interface |
| `src/order_book.cpp` | Order book implementation |
| `src/matching_engine.cpp` | Matching logic |
| `src/main.cpp` | Interactive CLI |
| `tests/test_matching_engine.cpp` | 37 comprehensive tests |

## Testing Scenarios

### Full Match
```
Sell 100 @ 100
Buy 100 @ 100
→ 1 trade, both fully filled
```

### Partial Match
```
Sell 100 @ 100
Buy 150 @ 100
→ 1 trade of 100, buy order remains for 50
```

### Price Priority
```
Sell 100 @ 102
Sell 100 @ 101
Sell 100 @ 100
Buy 150 @ 100
→ Matches best ask (100) first, then 101, then partial at 102
```

### Time Priority (FIFO)
```
Sell 100 @ 100 (first)
Sell 100 @ 100 (second)
Sell 100 @ 100 (third)
Buy 200 @ 100
→ First seller fully fills, second seller partially fills
```

## Performance Characteristics

- **Order submission**: O(log n)
- **Matching**: O(m log n) where m = trades
- **Order lookup**: O(1)
- **Typical latency**: <1ms per order
- **Memory overhead**: ~1KB per order

## Determinism

Same inputs always produce identical outputs:
- Enables auditing and dispute resolution
- Supports backtesting with guaranteed reproducibility
- Example: Replay 1000 orders → Same trades, same prices

## Common Operations

### View best bid/ask
```
Menu option 6: View order book
(Shows bid levels from highest, ask levels from lowest)
```

### Execute market order
```
Menu option 3 or 4
Price: (ignored, set to 0)
Quantity: 100
(Matches at best available prices)
```

### Track specific trades
```
Menu option 7: View trades
(Lists all executed trades with prices and quantities)
```

### Monitor events
```
Menu option 8: View events
(Shows order/trade/book update events in chronological order)
```

## Troubleshooting

**Build fails**: Ensure you have:
- g++ with C++20 support
- Run: `g++ --version` (need 10.0 or later)

**Tests fail**: Unlikely, but verify:
- Clean build: `rm -rf build && ./build.sh`
- Run tests again: `./build/test_matching_engine`

**CLI not responding**:
- Enter valid menu option (0-9)
- For orders, enter Price and Quantity when prompted
- Press Ctrl+C to force exit

## Next Steps

1. **Understand the code**: Read `include/matching_engine.h` comments
2. **Study examples**: See `EXAMPLES.md` for real-world scenarios
3. **Modify the engine**: Extend with new order types or features
4. **Add persistence**: Integrate with database for audit trail
5. **Build API**: Add REST endpoints for production use

## Architecture Overview

```
User Input (CLI)
    ↓
MatchingEngine::submit_order()
    ↓
Order Validation
    ↓
Matching Logic (match_order)
    ↓
Trade Execution
    ↓
Event Publishing
    ↓
Order Book Update
    ↓
Output (Events, Trades, Book State)
```

## Key Insights

1. **Determinism is critical**: Real trading systems must be auditable
2. **Price-time priority is fair**: Prevents front-running and favoritism
3. **Event-driven design enables flexibility**: Consumers can react to market data
4. **Efficient data structures matter**: Performance requires smart design
5. **Tests ensure correctness**: 37 tests cover edge cases and fairness rules

## Support

For detailed documentation:
- `README.md` - Complete architecture and design
- `EXAMPLES.md` - Real-world trading scenarios
- Test file `tests/test_matching_engine.cpp` - Examples of proper usage
