#pragma once

#include <boost/intrusive/slist.hpp>
#include <boost/intrusive/list.hpp>
#include <boost/intrusive/unordered_set.hpp>

namespace bi = boost::intrusive;

struct SetTag;
struct ListTag;

struct EntireOrder
    : public bi::unordered_set_base_hook<>
    , public bi::slist_base_hook<>
{
    uint64_t orderReference;
    uint32_t shares;
    uint16_t stockLocate;
    char buySellIndicator;

    bool operator==(const EntireOrder& other) const {
        return orderReference == other.orderReference;
    }
};

struct OrderHasher {
    size_t operator()(const EntireOrder& o) const { return o.orderReference; }
    size_t operator()(uint64_t key) const { return key; }
};

struct OrderEqual {
    bool operator()(const EntireOrder& a, const EntireOrder& b) const { return a.orderReference == b.orderReference; }
    bool operator()(uint64_t key, const EntireOrder& o) const { return key == o.orderReference; }
};

using OrderBook = bi::unordered_set<EntireOrder, bi::constant_time_size<true>>;

using FreeOrderList = bi::slist<EntireOrder>;

// to do ..