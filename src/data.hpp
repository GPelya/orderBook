#pragma once

#include <array>
#include <stddef.h>

constexpr size_t DATA_SIZE = 100 * 1024u * 1024u; // 100 MB

using Data = std::array<std::byte, DATA_SIZE>;

constexpr size_t MTU = 1472 * 10; // 512 1472 (max Ethernet)