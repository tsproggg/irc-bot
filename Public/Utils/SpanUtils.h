//
// Created by User on 28.10.2026.
//

#pragma once

#include <span>
#include <string>
#include <vector>

namespace Utils {
    std::span<std::byte> string_to_span(std::string& str);
    std::span<const std::byte> string_to_span(const std::string& str);

    std::span<std::byte> c_string_to_span(char* str, size_t size);
    std::span<const std::byte> c_string_to_span(const char* str, size_t size);

    std::span<std::byte> vector_to_span(std::vector<std::byte>& vec);
}
