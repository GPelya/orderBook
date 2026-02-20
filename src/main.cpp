#include <iostream>
#include <ranges>
#include <cstdint>

#include "util/monotonicTimer.hpp"
#include "data.hpp"
#include "util/mmapFile.hpp"
#include <memory_resource>

// --

#include <algorithm>
#include <string_view>
#include <unordered_map>
#include <list>

#include <boost/container/flat_map.hpp>
#include <boost/unordered/unordered_map.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/intrusive/unordered_set.hpp>
#include <boost/intrusive/slist.hpp>

#include <absl/container/flat_hash_map.h>

struct Order
{
    uint32_t shares;
    uint16_t stockLocate;
    char buySellIndicator;
};


// Intrusive

namespace bi = boost::intrusive;

struct SetTag;
struct ListTag;

struct EntireOrder
    : public bi::unordered_set_base_hook<bi::tag<SetTag>>
    , public bi::slist_base_hook<bi::tag<ListTag>>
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

using OrderBook = bi::unordered_set<
    EntireOrder,
    bi::base_hook<bi::unordered_set_base_hook<bi::tag<SetTag>>>,
    bi::constant_time_size<true>>;

using FreeOrderList = bi::slist<
    EntireOrder,
    bi::base_hook<bi::slist_base_hook<bi::tag<ListTag>>>>;
struct [[gnu::packed]] BaseOrder
{
    char     messageType;
    uint16_t stockLocate;
    uint16_t trackingNumber;
    uint8_t  timestamp[6];
};

struct [[gnu::packed]] AddOrder : BaseOrder{
    static constexpr auto SIGNATURE = 'A';

    uint64_t orderReference;
    char     buySellIndicator;
    uint32_t shares;
    char     stock[8];
    uint32_t price;
};

struct [[gnu::packed]] AddOrderMPID : BaseOrder {
    static constexpr auto SIGNATURE = 'F';

    uint64_t orderReference;
    char     buySellIndicator;
    uint32_t shares;
    char     stock[8];
    uint32_t price;
    char     attribution[4];     // MPID
};

struct [[gnu::packed]] OrderExecuted : BaseOrder {
    static constexpr auto SIGNATURE = 'E';

    uint64_t orderReference;
    uint32_t executedShares;
    uint64_t matchNumber;
};


struct [[gnu::packed]] OrderExecutedWithPrice : BaseOrder{
    static constexpr auto SIGNATURE = 'C';

    uint64_t orderReference;
    uint32_t executedShares;
    uint64_t matchNumber;
    char     printable;
    uint32_t executionPrice;
};

struct [[gnu::packed]] OrderCancel : BaseOrder {
    static constexpr auto SIGNATURE = 'X';

    uint64_t orderReference;
    uint32_t canceledShares;
};

struct [[gnu::packed]] OrderDelete : BaseOrder {
    static constexpr auto SIGNATURE = 'D';

    uint64_t orderReference;
};

struct [[gnu::packed]] OrderReplace : BaseOrder {
    static constexpr auto SIGNATURE = 'U';

    uint64_t originalOrderReference;
    uint64_t newOrderReference;
    uint32_t shares;
    uint32_t price;
};

size_t map[256] = {};


template<typename Map>
struct Operation
{
    Operation(Map& map)
        :m_map(map)
    {
    }

    void add(uint64_t orderReference,  uint32_t shares, uint16_t stockLocate, char buySellIndicator)
    {
        m_map[orderReference] = {
            .shares = shares,
            .stockLocate = stockLocate,
            .buySellIndicator = buySellIndicator
        };
    }

    void executed(uint64_t orderReference,  uint32_t executedShares)
    {
        const auto it = m_map.find(orderReference);
        if (it != std::end(m_map))
        {
            if (it->second.shares >= executedShares)
            {
                it->second.shares -= executedShares;
            }
            else
            {
                std::cout << "[Executed] Order shares is too small, id: " << orderReference << "\n";
            }

            if (it->second.shares == 0)
            {
                m_map.erase(it);
            }
        }
        else
        {
            std::cout << "[Executed] Order is not found, id: " << orderReference << "\n";
        }
    }

    void cancel(uint64_t orderReference,  uint32_t canceledShares)
    {
        const auto it = m_map.find(orderReference);
        if (it != std::end(m_map))
        {
            if (it->second.shares >= canceledShares)
            {
                it->second.shares -= canceledShares;
            }
            else
            {
                    std::cout << "[Cancel] Order shares is too small, id: " << orderReference << "\n";
            }

            if (it->second.shares == 0)
            {
                m_map.erase(it);
            }
        }
        else
        {
            std::cout << "[Cancel] Order is not found, id: " << orderReference << "\n";
        }
    }

    void deleteOrder(uint64_t orderReference)
    {
        const auto it = m_map.find(orderReference);
        if (it != std::end(m_map))
        {
            m_map.erase(it);
        }
        else
        {
            std::cout << "[Delete] Order is not found, id: " << orderReference << "\n";
        }
    }

    void replace(uint64_t originalOrderReference, uint64_t newOrderReference, uint32_t shares, uint16_t stockLocate)
    {
        const auto it = m_map.find(originalOrderReference);
        if (it != std::end(m_map))
        {
            Order oldOrder = it->second;
            m_map.erase(it);

            m_map[newOrderReference] = {
                .shares = shares,
                .stockLocate = stockLocate,
                .buySellIndicator = oldOrder.buySellIndicator
            };
        }
        else
        {
            std::cout << "[Replace] Order is not found, id: " << originalOrderReference << "\n";
        }
    }

    private:
        Map& m_map;
};

template<typename Map, typename Vec, typename FreeList>
struct IntrusiveOperation
{
    IntrusiveOperation(Map& map, Vec& vec, FreeList& freeList)
        :m_map(map), m_vec(vec), m_freeList(freeList)
    {
    }

    void add(uint64_t orderReference,  uint32_t shares, uint16_t stockLocate, char buySellIndicator)
    {
        m_vec.push_back({
            .shares = shares,
            .stockLocate = stockLocate,
            .buySellIndicator = buySellIndicator
        });
    }

    void executed(uint64_t orderReference,  uint32_t executedShares)
    {

    }

    void cancel(uint64_t orderReference,  uint32_t canceledShares)
    {

    }

    void deleteOrder(uint64_t orderReference)
    {

    }

    void replace(uint64_t originalOrderReference, uint64_t newOrderReference, uint32_t shares, uint16_t stockLocate)
    {

    }

    private:
        Map& m_map;
        Vec& m_vec;
        FreeList& m_freeList;
};

void processing(std::span<const std::byte> buffer, auto& operation)
{
    const std::byte* packagePtr = buffer.data() + 2u;
    const BaseOrder* baseOrderPtr = reinterpret_cast<const BaseOrder*>(packagePtr);

    const unsigned char messageType = std::byteswap(baseOrderPtr->messageType);

    map[messageType]++;

    switch (messageType)
    {
    case AddOrder::SIGNATURE:
        {
            const AddOrder* message = static_cast<const AddOrder*>(baseOrderPtr);
            operation.add(
                std::byteswap(message->orderReference),
                std::byteswap(message->shares),
                std::byteswap(message->stockLocate),
                std::byteswap(message->buySellIndicator));
        }
        break;
    case AddOrderMPID::SIGNATURE:
        {
            const AddOrderMPID* message = static_cast<const AddOrderMPID*>(baseOrderPtr);
            operation.add(
                std::byteswap(message->orderReference),
                std::byteswap(message->shares),
                std::byteswap(message->stockLocate),
                std::byteswap(message->buySellIndicator));
        }
        break;
    case OrderExecuted::SIGNATURE:
        {
            const OrderExecuted* message = static_cast<const OrderExecuted*>(baseOrderPtr);
            operation.executed(
                std::byteswap(message->orderReference),
                std::byteswap(message->executedShares));

        }
        break;

    case OrderExecutedWithPrice::SIGNATURE:
        {
            const OrderExecutedWithPrice* message = static_cast<const OrderExecutedWithPrice*>(baseOrderPtr);
            operation.executed(
                std::byteswap(message->orderReference),
                std::byteswap(message->executedShares));
        }
        break;
    case OrderCancel::SIGNATURE:
        {
            const OrderCancel* message = static_cast<const OrderCancel*>(baseOrderPtr);
            operation.cancel(
                std::byteswap(message->orderReference),
                std::byteswap(message->canceledShares));
        }
        break;
    case OrderDelete::SIGNATURE:
        {
            const OrderDelete* message = static_cast<const OrderDelete*>(baseOrderPtr);
            operation.deleteOrder(std::byteswap(message->orderReference));
        }
        break;
    case OrderReplace::SIGNATURE:
        {
            const OrderReplace* message = static_cast<const OrderReplace*>(baseOrderPtr);
            operation.replace(
                std::byteswap(message->originalOrderReference),
                std::byteswap(message->newOrderReference),
                std::byteswap(message->shares),
                std::byteswap(message->stockLocate));
        }
        break;
    default:
        break;
    }
}

int main() {

    const char* filepath = "07302019.NASDAQ_ITCH50";
    auto mmapFile = MmapFile::create(filepath);
    if (!mmapFile)
    {
        return -1;
    }

    std::span<const std::byte> data = mmapFile->getData();

    std::cout << "Address: " << data.data() << std::endl;

    uint16_t min = std::numeric_limits<uint16_t>::max();
    uint16_t max = std::numeric_limits<uint16_t>::min();

    size_t count = 0;

    //struct IdentityHash {
    //    using is_avalanching = std::true_type;
//
    //    size_t operator()(uint64_t key) const noexcept {
    //       return static_cast<size_t>(key * 11400714819323198485llu);
     //   }
    //};

    //std::pmr::monotonic_buffer_resource pool;

    //using Map = std::unordered_map<uint64_t, Order>;
    //using Map = absl::flat_hash_map<uint64_t, Order>;
    //using Map = boost::container::flat_map<uint64_t, Order>;
    //using Map = boost::unordered::unordered_flat_map<uint64_t, Order>;


    //Map orderMap;
    //Operation<Map> operation(orderMap);




    std::vector<EntireOrder> storage;
    storage.reserve(100000);

    OrderBook::bucket_type buckets[10000];
    OrderBook orderMap(OrderBook::bucket_traits(buckets, 10000));

    FreeOrderList freeOrderList;

    //IntrusiveOperation operation(orderMap, storage, freeOrderList);

    MonotonicTimer<>::measure("Iterate all data", [&](){
        std::span<const std::byte> buffer = data;
        while (buffer.size() >= 3) {
            const uint16_t len = std::byteswap(*reinterpret_cast<const uint16_t*>(buffer.data()));

            max = std::max(max, len);
            min = std::min(min, len);

            if (2u + len > buffer.size()) {
                std::cout << "Warning: Incomplete packet at the end of file.\n";
                break;
            }

            //processing(buffer, operation);

            //std::cout << "Len: " << len << "\n";

            //auto packet = buffer.subspan(0, 2 + len);

            count++;

            buffer = buffer.subspan(2 + len);
        }
    });

    for(int i = 0; i < sizeof(map) / sizeof(size_t); i++)
    {
        const auto v = map[i];
        if (v != 0)
        {
            std::cout << (char)i << ": " << v << std::endl;
        }
    }

    std::cout << "Count of packet: " << count << "\n";


    std::cout << "Min len: " << min << " Max len: " << max << "\n";


    return 0;
}
