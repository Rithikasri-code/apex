# Apex FIX 4.2 Protocol & Microstructure Specification

The Apex Matching Engine natively accepts raw FIX 4.2 byte streams via lock-free ring buffers, executing deterministic zero-copy serialization into the central limit order book.

## Supported FIX 4.2 Tags

| Tag | Field Name | Type | Description |
|---|---|---|---|
| `8` | `BeginString` | String | Fixed to `FIX.4.2` |
| `9` | `BodyLength` | Int | Byte count of payload between Tag 9 and Tag 10 |
| `35` | `MsgType` | Char | `D` (New Order Single), `8` (Execution Report), `F` (Cancel) |
| `11` | `ClOrdID` | String | Client-assigned order identifier |
| `37` | `OrderID` | Int64 | Internal exchange-assigned identifier |
| `55` | `Symbol` | String | Ticker instrument (e.g. `BTC-USD`, `ETH-USD`) |
| `54` | `Side` | Char | `1` = Buy, `2` = Sell |
| `38` | `OrderQty` | Int32 | Order volume in standard contract lots |
| `44` | `Price` | Fixed-Point | Scaled limit price (fixed-point integer precision) |
| `40` | `OrdType` | Char | `1` = Market, `2` = Limit |
| `59` | `TimeInForce` | Char | `0` = Day, `1` = GTC, `3` = IOC, `4` = FOK |
| `150` | `ExecType` | Char | `0` = New, `1` = Partial, `2` = Fill, `4` = Cancel, `8` = Reject |
| `39` | `OrdStatus` | Char | Current aggregate status of the order |
| `10` | `CheckSum` | String | 3-digit zero-padded modulo 256 checksum |

## Architecture

```mermaid
flowchart LR
    A["Raw TCP / SOH Stream"] --> B["FixParser (Zero-Allocation)"]
    B --> C["apex::Order Intrusive POD"]
    C --> D["SPSC Lock-Free RingBuffer"]
    D --> E["apex::OrderBook Engine"]
    E --> F["MarketDataPublisher (L2)"]
    E --> G["FixGenerator (ExecutionReport)"]
```
