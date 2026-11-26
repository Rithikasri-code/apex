#pragma once

#include "fix_types.hpp"
#include <string>
#include <string_view>
#include <cstdio>
#include <cstdint>

namespace apex::protocol {

class FixGenerator {
public:
    static std::string format_execution_report(
        int64_t seq_num,
        std::string_view cl_ord_id,
        uint64_t order_id,
        uint64_t exec_id,
        char exec_type,
        char ord_status,
        std::string_view symbol,
        char side,
        uint32_t order_qty,
        int64_t price_fixed,
        uint32_t last_shares,
        int64_t last_px_fixed,
        uint32_t leaves_qty,
        uint32_t cum_qty,
        std::string_view sender_comp_id = "APEX",
        std::string_view target_comp_id = "CLIENT"
    ) {
        // Construct body fields
        std::string body;
        body.reserve(256);

        auto append_tag_val = [](std::string& s, int tag, std::string_view val) {
            s.append(std::to_string(tag));
            s.push_back('=');
            s.append(val);
            s.push_back(SOH);
        };

        auto append_tag_int = [](std::string& s, int tag, int64_t val) {
            s.append(std::to_string(tag));
            s.push_back('=');
            s.append(std::to_string(val));
            s.push_back(SOH);
        };

        auto append_tag_fixed = [](std::string& s, int tag, int64_t price, int64_t scale = 10000) {
            s.append(std::to_string(tag));
            s.push_back('=');
            int64_t whole = price / scale;
            int64_t frac = price % scale;
            if (frac < 0) frac = -frac;
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%lld.%04lld", static_cast<long long>(whole), static_cast<long long>(frac));
            s.append(buf);
            s.push_back(SOH);
        };

        // Header
        append_tag_val(body, tags::MsgType, "8");
        append_tag_val(body, tags::SenderCompID, sender_comp_id);
        append_tag_val(body, tags::TargetCompID, target_comp_id);
        append_tag_int(body, tags::MsgSeqNum, seq_num);
        append_tag_val(body, tags::SendingTime, "20261126-12:00:00.000");

        // Body
        append_tag_int(body, tags::OrderID, static_cast<int64_t>(order_id));
        append_tag_val(body, tags::ClOrdID, cl_ord_id);
        append_tag_int(body, tags::ExecID, static_cast<int64_t>(exec_id));
        append_tag_val(body, tags::ExecType, std::string_view(&exec_type, 1));
        append_tag_val(body, tags::OrdStatus, std::string_view(&ord_status, 1));
        append_tag_val(body, tags::Symbol, symbol);
        append_tag_val(body, tags::Side, std::string_view(&side, 1));
        append_tag_int(body, tags::OrderQty, order_qty);
        append_tag_fixed(body, tags::Price, price_fixed);
        append_tag_int(body, tags::LastShares, last_shares);
        append_tag_fixed(body, tags::LastPx, last_px_fixed);
        append_tag_int(body, tags::LeavesQty, leaves_qty);
        append_tag_int(body, tags::CumQty, cum_qty);

        // Standard header with BodyLength
        std::string full_msg;
        full_msg.reserve(body.size() + 32);
        full_msg.append("8=FIX.4.2");
        full_msg.push_back(SOH);
        full_msg.append("9=");
        full_msg.append(std::to_string(body.size()));
        full_msg.push_back(SOH);
        full_msg.append(body);

        // CheckSum
        uint32_t sum = 0;
        for (char c : full_msg) {
            sum += static_cast<uint8_t>(c);
        }
        int checksum = static_cast<int>(sum % 256);
        char chk_buf[16];
        std::snprintf(chk_buf, sizeof(chk_buf), "10=%03d\x01", checksum);
        full_msg.append(chk_buf);

        return full_msg;
    }
};

} // namespace apex::protocol
