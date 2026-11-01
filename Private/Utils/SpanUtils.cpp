//
// Created by User on 28.10.2026.
//

#include "../../Public/Utils/SpanUtils.h"

std::span<std::byte> Utils::string_to_span(std::string& str) {
    return {
        reinterpret_cast<std::byte*>(str.data()), str.size()
    };
}

std::span<const std::byte> Utils::string_to_span(const std::string& str) {
    return {
        reinterpret_cast<const std::byte*>(str.data()), str.size()
    };
}

std::span<std::byte> Utils::c_string_to_span(char* str, size_t size) {
    return {
        reinterpret_cast<std::byte*>(str), size
    };
}

std::span<const std::byte> Utils::c_string_to_span(const char* str, size_t size) {
    return {
        reinterpret_cast<const std::byte*>(str), size
    };
}

std::span<std::byte> Utils::vector_to_span(std::vector<std::byte>& vec) {
    return {
        vec.data(), vec.size()
    };
}
