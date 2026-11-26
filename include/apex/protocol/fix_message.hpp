#pragma once

#include "fix_types.hpp"
#include <string_view>
#include <charconv>
#include <cstdint>
#include <optional>

namespace apex::protocol {

struct FixField {
    int tag{0};
    std::string_view value{};

    [[nodiscard]] int64_t as_int(int64_t default_val = 0) const noexcept {
        int64_t result = 0;
        auto [ptr, ec] = std::from_chars(value.data(), value.data() + value.size(), result);
        return (ec == std::errc{}) ? result : default_val;
    }

    [[nodiscard]] double as_double(double default_val = 0.0) const noexcept {
        // Fast float parsing or fallback
        try {
            return std::stod(std::string(value));
        } catch (...) {
            return default_val;
        }
    }

    [[nodiscard]] int64_t as_price_fixed(int64_t multiplier = 10000) const noexcept {
        // Parses floating string like "150.25" into integer fixed-point (1502500 for scale 10000)
        int64_t whole = 0;
        int64_t frac = 0;
        int64_t frac_div = 1;
        bool in_frac = false;
        bool negative = false;
        size_t idx = 0;

        if (idx < value.size() && value[idx] == '-') {
            negative = true;
            idx++;
        }

        while (idx < value.size()) {
            char c = value[idx++];
            if (c == '.') {
                in_frac = true;
                continue;
            }
            if (c >= '0' && c <= '9') {
                if (!in_frac) {
                    whole = whole * 10 + (c - '0');
                } else if (frac_div < multiplier) {
                    frac = frac * 10 + (c - '0');
                    frac_div *= 10;
                }
            }
        }

        // Align fraction with multiplier
        while (frac_div < multiplier) {
            frac *= 10;
            frac_div *= 10;
        }

        int64_t res = whole * multiplier + frac;
        return negative ? -res : res;
    }

    [[nodiscard]] char as_char() const noexcept {
        return value.empty() ? '\0' : value.front();
    }
};

} // namespace apex::protocol
