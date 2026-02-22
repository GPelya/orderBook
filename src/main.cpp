#include <iostream>


#include "market/processing.hpp"
#include "util/monotonicTimer.hpp"
#include "util/mmapFile.hpp"
#include "market/orderBook.hpp"

// --

/*
#include <algorithm>
#include <string_view>
#include <unordered_map>
#include <list>
#include <memory_resource>
#include <boost/container/flat_map.hpp>
#include <boost/unordered/unordered_map.hpp>
#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_node_map.hpp>
#include <boost/container/pmr/polymorphic_allocator.hpp>
#include <boost/container/pmr/monotonic_buffer_resource.hpp>
#include <boost/container/deque.hpp>

#include <absl/container/flat_hash_map.h>

#include <mutex>
#include <thread>
#include <chrono>
*/

int main() {

    // from https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/
    // 2GB - 69'292'047 ITCH packages
    const char* filepath = "07302019.NASDAQ_ITCH50";
    auto mmapFile = MmapFile::create(filepath);
    if (!mmapFile)
    {
        return -1;
    }

    // std::mutex mutex;

    /*
    auto th = std::thread{[&](){
        while(true)
        {
            std::unique_lock lock(mutex);
            std::this_thread::sleep_for(std::chrono::milliseconds(0));
        }
    }};
    */

    std::span<const std::byte> data = mmapFile->getData();

    std::cout << "Address: " << data.data() << std::endl;

    // max and min size of ITCH50 package
    Range<> packageLen;

    // count packages in the file
    size_t count = 0;

    // Address: 0x713c2de00000
    // Warning: Incomplete packet at the end of file.
    // [Timer] Iterate all data: 17443 ms
    // Count of packet: 69292047
    // Min len: 12 Max len: 50

    // 3'972'484 packet per second !

    //struct IdentityHash {
    //    using is_avalanching = std::true_type;
    //
    //    size_t operator()(uint64_t key) const noexcept {
    //       return static_cast<size_t>(key * 11400714819323198485llu);
     //   }
    //};

    // Max items in order bool: 1792978
    //std::vector<std::byte> dataVector;
    //dataVector.reserve(1.1 * 1792978 * ((sizeof(Order) + sizeof(uint64_t))));
    //std::pmr::monotonic_buffer_resource pool(dataVector.data(), dataVector.size());

    //std::pmr::monotonic_buffer_resource pool;
    //boost::container::pmr::monotonic_buffer_resource bootPool;


    // Count of ITCH50 packet: 69'292'047

    // with default allocator
    // using Map = std::map<uint64_t, Order>;                                   // 34572 ms <= std::map
    // using Map = std::unordered_map<uint64_t, Order>;                         // 16537 ms <= std::unordered_map
    // using Map = absl::flat_hash_map<uint64_t, Order>;                        // 10058 ms <= absl::flat_hash_map
    // using Map = boost::container::flat_map<uint64_t, Order>;                 // > 100 s <= boost::container::flat_map
    // using Map = boost::unordered::unordered_flat_map<uint64_t, Order>;       //  5317 ms <= boost::unordered::unordered_flat_map
    // using Map = boost::unordered::unordered_node_map<uint64_t, Order>;       // 10449 ms <= boost::unordered::unordered_node_map

    // with monotonic_buffer_resource allocator
    // using Map = std::pmr::map<uint64_t, Order>;                              // 22136 ms <= std::pmr::map
    // using Map = std::pmr::unordered_map<uint64_t, Order>;                    // 13623 ms <= std::pmr::unordered_map
    // using Map = absl::flat_hash_map< uint64_t, Order,
    //    absl::container_internal::hash_default_hash<uint64_t>,
    //    std::equal_to<uint64_t>,
    //    std::pmr::polymorphic_allocator<std::pair<const uint64_t, Order>>>;   // 10252 ms <= absl::flat_hash_map
    // using Map = boost::container::flat_map<uint64_t, Order, std::less<uint64_t>,
    //    boost::container::pmr::polymorphic_allocator<
    //        std::pair<uint64_t, Order>>>;                                     //  > 100 s <= boost::container::flat_map
    // using Map = boost::unordered_flat_map<uint64_t, Order,
    //    boost::hash<uint64_t>, std::equal_to<uint64_t>,
    //    boost::container::pmr::polymorphic_allocator<
    //        std::pair<const uint64_t, Order>>>;                               // 5937 ms <= boost::unordered_flat_map
    // using Map = boost::unordered_node_map<uint64_t, Order,
    //    boost::hash<uint64_t>, std::equal_to<uint64_t>,
    //    boost::container::pmr::polymorphic_allocator<
    //        std::pair<const uint64_t, Order>>>;                                // 8006 ms <= boost::unordered_node_map

//    31,288,235,993      task-clock                       #    0.997 CPUs utilized <- good
//               841      context-switches                 #   26.879 /sec
//                81      cpu-migrations                   #    2.589 /sec
//           146,849      page-faults                      #    4.693 K/sec
//    34,755,554,038      instructions                     #    0.45  insn per cycle <- not so good !
//    76,912,032,328      cycles                           #    2.458 GHz
//     5,177,942,435      branches                         #  165.492 M/sec
//       207,628,573      branch-misses                    #    4.01% of all branches !!!! <- not so good !

//      31.369073857 seconds time elapsed

// 30.860249000 seconds user
// 0.438378000 seconds sys

/*

    Address: 0x7d7ac9600000
    Warning: Incomplete packet at the end of file.
    [Timer] Iterate all data: 27725 ms
    Count of packet: 69292047
    Min len: 12 Max len: 50
    Max items in order bool: 1792978
    -------
    2'499'262 packages per sec
*/

    // Order book with all stocks
    Market::OrderBook orderBook;

    MonotonicTimer<>::measure("Iterate all data", [&](){
        std::span<const std::byte> buffer = data;

        // foreach ITCH packages from the fle
        while (buffer.size() >= 3) {
            const uint16_t len = std::byteswap(*reinterpret_cast<const uint16_t*>(buffer.data()));

            // std::unique_lock lock(mutex);
            // std::this_thread::sleep_for(std::chrono::milliseconds(1));

            // collect statistic of package size
            packageLen.update(len);

            if (2u + len > buffer.size()) {
                std::cout << "Warning: Incomplete packet at the end of file.\n";
                break;
            }

            // build the order book, skeep two firs byte of the package size
            Market::processing(buffer.subspan(2, len), orderBook);

            //std::cout << "Len: " << len << "\n";

            //auto packet = buffer.subspan(0, 2 + len);

            count++;

            buffer = buffer.subspan(2 + len);
        }
    });

    /*
    for(int i = 0; i < sizeof(map) / sizeof(size_t); i++)
    {
        const auto v = map[i];
        if (v != 0)
        {
            std::cout << (char)i << ": " << v << std::endl;
        }
    }
    */

    std::cout << "Count of packet: " << count << std::endl;

    std::cout << "Min len: " << packageLen.min << " Max len: " << packageLen.max << std::endl;
    std::cout << "Max items in order bool: " <<  orderBook.getMaxMapSize() << std::endl;

    return 0;
}
