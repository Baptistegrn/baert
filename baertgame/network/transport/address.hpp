#pragma once
#include <cstdint>
#include <compare>

namespace baert
{
struct Address
{
    uint32_t ip;
    uint16_t port;

    /// generate !=, ==, <, etc... automatically
    auto operator<=>(const Address &) const = default;
};
}