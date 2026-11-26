#pragma once

#include "fix_types.hpp"
#include "fix_message.hpp"
#include <array>
#include <string_view>
#include <span>

namespace apex::protocol {

class FixParser {
public:
    static constexpr size_t MAX_FIELDS = 64;

    struct ParsedMessage {
        std::array<FixField, MAX_FIELDS> fields{};
        size_t field_count{0};
        FixMsgType msg_type{FixMsgType::Unknown};
        int32_t body_length{0};
        int32_t checksum{0};
        bool valid_checksum{false};

        [[nodiscard]] const FixField* get_field(int tag) const noexcept {
            for (size_t i = 0; i < field_count; ++i) {
                if (fields[i].tag == tag) {
                    return &fields[i];
                }
            }
            return nullptr;
        }

        [[nodiscard]] std::string_view get_value(int tag, std::string_view default_val = {}) const noexcept {
            const auto* f = get_field(tag);
            return f ? f->value : default_val;
        }
    };

    // Parse a contiguous buffer containing a single FIX message
    static bool parse(std::string_view buffer, ParsedMessage& out) noexcept {
        out.field_count = 0;
        out.msg_type = FixMsgType::Unknown;
        out.valid_checksum = false;

        if (buffer.size() < 16) return false;

        const char* ptr = buffer.data();
        const char* const end = ptr + buffer.size();
        const char* checksum_start = nullptr;

        while (ptr < end && out.field_count < MAX_FIELDS) {
            // Find tag
            int tag = 0;
            while (ptr < end && *ptr >= '0' && *ptr <= '9') {
                tag = tag * 10 + (*ptr - '0');
                ptr++;
            }

            if (ptr >= end || *ptr != '=') return false;
            ptr++; // Skip '='

            // Value start
            const char* val_start = ptr;
            if (tag == tags::CheckSum) {
                checksum_start = val_start - 3; // Tag 10= starts here
            }

            // Find delimiter SOH or standard ASCII delimiter '\x01' or '|' fallback for tests
            while (ptr < end && *ptr != SOH && *ptr != '|') {
                ptr++;
            }

            std::string_view val(val_start, static_cast<size_t>(ptr - val_start));
            out.fields[out.field_count++] = FixField{tag, val};

            if (tag == tags::MsgType && !val.empty()) {
                out.msg_type = static_cast<FixMsgType>(val[0]);
            } else if (tag == tags::BodyLength) {
                out.body_length = static_cast<int32_t>(out.fields[out.field_count - 1].as_int());
            } else if (tag == tags::CheckSum) {
                out.checksum = static_cast<int32_t>(out.fields[out.field_count - 1].as_int());
            }

            if (ptr < end) {
                ptr++; // Skip delimiter
            }
        }

        // Validate Checksum if Tag 10 was present
        if (checksum_start && checksum_start >= buffer.data()) {
            uint32_t sum = 0;
            const char* check_ptr = buffer.data();
            while (check_ptr < checksum_start) {
                sum += static_cast<uint8_t>(*check_ptr++);
            }
            int calculated_checksum = static_cast<int>(sum % 256);
            out.valid_checksum = (calculated_checksum == out.checksum);
        } else {
            out.valid_checksum = true; // Permissive if checksum tag is omitted
        }

        return out.field_count > 0;
    }
};

} // namespace apex::protocol
