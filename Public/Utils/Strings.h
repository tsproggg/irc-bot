//
// Created by User on 05.11.2026.
//

#pragma once

#include <algorithm>
#include <string>

namespace Utils {
    inline void trim_end(std::string& str) {
        constexpr std::string_view whitespace = " \t\n\r\f\v";
        const auto first = str.find_first_not_of(whitespace);
        if (first == std::string_view::npos) {
            str = ""; // String is empty or all whitespace
            return;
        }
        const auto last = str.find_last_not_of(whitespace);
        str = str.substr(first, (last - first + 1));
    }

    inline bool is_nickname_char(const unsigned char c) {
        return std::isalnum(c) != 0 || c == '_' || c == '-' || c == '[' || c == ']' ||
               c == '\\' || c == '`' || c == '^' || c == '{' || c == '}' || c == '|';
    }

    inline std::string lowercase(std::string value) {
        std::ranges::transform(value, value.begin(), [](const unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return value;
    }

}
