/// @file ReleaseDate.h
/// The release date compiled into a build ("2026-12-05"), as the Unix time coversBuild() takes.
/// No JUCE: the tests build it on its own.
#pragma once

#include <cstdint>
#include <string_view>

namespace demos {

/// Days from 1970-01-01 to a civil date (Howard Hinnant's days_from_civil).
constexpr std::int64_t daysFromCivil(std::int64_t y, unsigned m, unsigned d) noexcept {
    y -= m <= 2 ? 1 : 0;
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
    const auto yoe = static_cast<unsigned>(y - era * 400);
    const unsigned mp = m > 2 ? m - 3 : m + 9; // March is month 0
    const unsigned doy = (153 * mp + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

/// "YYYY-MM-DD" as Unix seconds at 00:00 UTC; 0 when it isn't such a date.
constexpr std::int64_t parseReleaseDate(std::string_view s) noexcept {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') {
        return 0;
    }
    std::int64_t parts[3] = {0, 0, 0};
    const std::size_t starts[3] = {0, 5, 8};
    const std::size_t lengths[3] = {4, 2, 2};
    for (int p = 0; p < 3; ++p) {
        for (std::size_t i = 0; i < lengths[p]; ++i) {
            const char c = s[starts[p] + i];
            if (c < '0' || c > '9') {
                return 0;
            }
            parts[p] = parts[p] * 10 + (c - '0');
        }
    }
    if (parts[1] < 1 || parts[1] > 12 || parts[2] < 1 || parts[2] > 31) {
        return 0;
    }
    return daysFromCivil(parts[0], static_cast<unsigned>(parts[1]),
                         static_cast<unsigned>(parts[2])) *
           86400;
}

} // namespace demos
