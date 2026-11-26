#pragma once

#include <cstdint>
#include <string_view>

namespace apex::protocol {

// SOH delimiter standard for FIX protocol
inline constexpr char SOH = '\x01';

// Standard FIX 4.2 Message Types
enum class FixMsgType : char {
    Heartbeat          = '0',
    TestRequest        = '1',
    ResendRequest      = '2',
    Reject             = '3',
    SequenceReset      = '4',
    Logout             = '5',
    ExecutionReport    = '8',
    OrderCancelReject  = '9',
    Logon              = 'A',
    NewOrderSingle     = 'D',
    OrderCancelRequest = 'F',
    MarketDataRequest  = 'V',
    MarketDataSnapshot = 'W',
    MarketDataIncremental = 'X',
    Unknown            = '?'
};

// Common FIX 4.2 Tags
namespace tags {
    inline constexpr int BeginString          = 8;
    inline constexpr int BodyLength           = 9;
    inline constexpr int CheckSum             = 10;
    inline constexpr int ClOrdID              = 11;
    inline constexpr int CumQty               = 14;
    inline constexpr int ExecID               = 17;
    inline constexpr int LastPx               = 31;
    inline constexpr int LastShares           = 32;
    inline constexpr int MsgSeqNum            = 34;
    inline constexpr int MsgType              = 35;
    inline constexpr int OrderID              = 37;
    inline constexpr int OrderQty             = 38;
    inline constexpr int OrdStatus            = 39;
    inline constexpr int OrdType              = 40;
    inline constexpr int OrigClOrdID          = 41;
    inline constexpr int Price                = 44;
    inline constexpr int SenderCompID         = 49;
    inline constexpr int SendingTime          = 52;
    inline constexpr int Side                 = 54;
    inline constexpr int Symbol               = 55;
    inline constexpr int Text                 = 58;
    inline constexpr int TimeInForce          = 59;
    inline constexpr int TransactTime         = 60;
    inline constexpr int ExecType             = 150;
    inline constexpr int LeavesQty            = 151;
}

// Side mapping (FIX 54)
namespace side {
    inline constexpr char Buy  = '1';
    inline constexpr char Sell = '2';
}

// Order Type mapping (FIX 40)
namespace ord_type {
    inline constexpr char Market = '1';
    inline constexpr char Limit  = '2';
    inline constexpr char Stop   = '3';
}

// Time In Force mapping (FIX 59)
namespace tif {
    inline constexpr char Day = '0';
    inline constexpr char GTC = '1';
    inline constexpr char IOC = '3';
    inline constexpr char FOK = '4';
}

// Execution Type / Order Status (FIX 150 / 39)
namespace exec_status {
    inline constexpr char New              = '0';
    inline constexpr char PartiallyFilled  = '1';
    inline constexpr char Filled           = '2';
    inline constexpr char DoneForDay       = '3';
    inline constexpr char Canceled         = '4';
    inline constexpr char Replaced         = '5';
    inline constexpr char PendingCancel    = '6';
    inline constexpr char Stopped          = '7';
    inline constexpr char Rejected         = '8';
    inline constexpr char Suspended        = '9';
    inline constexpr char PendingNew       = 'A';
    inline constexpr char Expired          = 'C';
}

} // namespace apex::protocol
