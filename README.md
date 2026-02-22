# ITCH 5.0 Order Book Builder

This project is a high-performance C++ application for processing NASDAQ ITCH 5.0 data feeds. It can build and maintain a complete order book from an ITCH data file. The application can run in two modes: as a standalone file processor or as a client-server system where a server streams ITCH data to a client over UDP.

## Features

- **ITCH 5.0 Parsing**: Parses binary ITCH 5.0 messages.
- **Order Book Management**: Constructs and maintains a full order book, tracking orders, price levels, and stock volumes.
- **High Performance**: Optimized for speed, using memory-mapped files and efficient data structures. The core order book uses `boost::unordered_flat_map` based on performance analysis.
- **Client-Server Architecture**: A server can stream ITCH data to a client, which then constructs the order book.
- **Standalone Mode**: Can process a local ITCH 5.0 data file and build the order book directly.
- **Modern C++**: Written in C++23, leveraging many modern features for safety, performance, and expressiveness.

## Order Book Architecture

The core of the application is the `Market::OrderBook` class, which is designed with a hierarchical structure to manage market data efficiently. The full implementation can be found in `src/market/orderBook.hpp`.

The architecture is composed of four main structures:

1.  **`OrderBook`**: The top-level class that orchestrates the entire market state. It holds two primary maps:
    -   `m_orderMap`: A map of every individual order, keyed by its unique `OrderReference`. This provides O(1) average-case complexity for accessing any order in the system.
    -   `m_stockMap`: A map where each entry represents a single tradeable stock, keyed by `StockLocate`. This groups all relevant data for a stock together.

2.  **`Stock`**: This struct represents a single instrument (e.g., a stock like MSFT). It contains:
    -   `priceLevelMap`: A map of all active price levels for the stock, keyed by `Price`. This provides fast access to a price level.
    -   `priceAskLevelSet` & `priceBidLevelSet`: Two intrusive sets that provide a sorted view of the bid and ask price levels. This is critical for efficiently finding the best bid and offer (BBO).

3.  **`PriceLevel`**: This struct represents a single price point on the book for a given stock. It contains:
    -   An intrusive hook (`boost::intrusive::set_base_hook<>`) that allows it to be part of the `Stock`'s intrusive sets without extra memory allocations.
    -   `orderQueue`: A `std::vector` of `OrderReference`s that maintains the time priority of all individual orders at this exact price.

4.  **`Order`**: This struct holds the data for a single order, such as the number of shares, price, and side (buy/sell).

### How It Works: Adding an Order

When a new "Add Order" message is processed, the following sequence occurs:
1.  The `OrderBook` uses the message's `StockLocate` to find the correct `Stock` object in `m_stockMap`.
2.  Within that `Stock`, it uses the `Price` to find the correct `PriceLevel` object in its `priceLevelMap`. If a `PriceLevel` for that price does not yet exist, a new one is created and inserted into both the `priceLevelMap` and the appropriate intrusive set (`priceAskLevelSet` or `priceBidLevelSet`).
3.  A new `Order` object is created and stored in the global `m_orderMap`.
4.  The `OrderReference` for the new order is pushed to the back of the `orderQueue` vector inside the corresponding `PriceLevel`, ensuring time priority.
5.  Aggregate volume data in the `Stock` object is updated.

This design allows for both fast, unordered access when needed (e.g., cancelling an order by its ID) and fast, ordered access where required (e.g., retrieving the current best bid).

## Modern C++ Features Used

This project utilizes several modern C++ features to improve code quality and performance.

- **C++23 `std::expected`**: Used for error handling in the data transfer layer. This allows functions to return either a value or an error, avoiding exceptions for predictable failures. See `DataTransfer::EmptyResult` in `src/dataTransfer/dataTransferInterface.hpp`.

- **C++23 `std::byteswap`**: Used throughout the message processing logic to efficiently handle endianness conversions when reading binary data from the ITCH feed. See its usage in `Market::classicSwitchProcessing` in `src/market/processing.hpp`.

- **C++20 Concepts**: Used to define interfaces and constraints for templates. This improves compiler diagnostics and makes the code more self-documenting. See `CClient`, `CServer` in `src/dataTransfer/dataTransferInterface.hpp`, and `CMarketState` in `src/market/marketStateInterface.hpp`.

- **C++20 `std::span`**: Used for passing non-owning views of contiguous data, such as memory-mapped file buffers and network packets, without incurring copying costs. See its usage in `main()` in `src/main.cpp` and `Protocol::receiveData` in `src/protocol/protocol.hpp`.

- **C++17 `std::variant`**, **`std::visit`**, and **`std::monostate`**: These are the foundation of the "modern" message processing strategy, providing a type-safe, sum-type implementation for handling different ITCH message types. See `ItchMessage` and `modernWayProcessing` in `src/market/processing.hpp`.

- **C++17 Fold Expressions**: Employed in the `getItchMessage` factory function to concisely unpack a `std::tuple` of message types and construct the correct `std::variant` alternative at compile time. See `getItchMessage` in `src/market/processing.hpp`.

- **C++17 `std::pmr` (Polymorphic Memory Resources)**: The performance impact of using `std::pmr::monotonic_buffer_resource` was investigated (see *Performance Analysis*) to evaluate its potential for accelerating map insertions. See the commented-out code in `src/main.cpp`.

## Container Strategy

The selection of data structures is critical for the performance of the order book. The following containers are used for specific reasons:

- **`boost::unordered::unordered_flat_map`**: This is used for the main order map (`m_orderMap`) that stores all individual orders.
    - **Why**: As shown in the *Performance Analysis* section, this container provided the best insertion performance among all tested hash maps, which is the most frequent operation in this application.
    - **Source**: See `Market::OrderBook::OrderMap` in `src/market/orderBook.hpp`.

- **`boost::unordered::unordered_node_map`**: This is used to store the collection of stocks (`m_stockMap`) and the price levels within each stock (`priceLevelMap`).
    - **Why**: This container guarantees that references and pointers to its elements remain stable even after insertions or deletions. This stability is a mandatory requirement for using `boost::intrusive::set`, which stores pointers to the `PriceLevel` objects.
    - **Source**: See `Market::OrderBook::StockMap` and `Market::Stock::PriceLevelMap` in `src/market/orderBook.hpp`.

- **`boost::intrusive::set`**: This is used to maintain sorted collections of price levels (`priceAskLevelSet` and `priceBidLevelSet`) for each stock.
    - **Why**: Intrusive containers store their bookkeeping information directly within the elements they hold. This avoids a separate memory allocation for each container node, which significantly improves performance and cache locality compared to a standard `std::set`.
    - **Source**: See `Market::Stock::PriceLevelSet` in `src/market/orderBook.hpp`.

- **`std::vector`**: Used to maintain the queue of orders at each price level (`orderQueue`).
    - **Why**: `std::vector` provides a good balance of fast, contiguous iteration and efficient amortized constant-time insertions at the end (`push_back`), which matches the FIFO (First-In, First-Out) nature of orders at a specific price.
    - **Source**: See `Market::Stock::PriceLevel::OrderQueue` in `src/market/orderBook.hpp`.

- **`std::array`**: Used as a fixed-size buffer for network data reception.
    - **Why**: It is a stack-allocated container with a compile-time fixed size. This is extremely efficient for buffers where the maximum size (e.g., UDP packet size) is known in advance, as it avoids the overhead of heap allocation.
    - **Source**: See the buffer in `Protocol::receiveData` in `src/protocol/protocol.hpp`.

## Prerequisites

Before you begin, ensure you have the following installed on your system:

-   **CMake** (version 3.20 or higher)
-   A **C++23 compatible compiler** (e.g., GCC 12 or later, Clang 15 or later)
-   **Boost** libraries (specifically `container`)
-   **Abseil** library

## Building the Project

1.  **Clone the repository:**
    ```bash
    git clone <repository-url>
    cd <repository-directory>
    ```

2.  **Create a build directory:**
    ```bash
    mkdir build
    cd build
    ```

3.  **Configure the project with CMake:**
    ```bash
    cmake ..
    ```

4.  **Build the project:**
    ```bash
    make
    ```
    This will compile three executables: `orderBook`, `server`, and `client` in the `build/bin` directory.

## Running the Application

### Standalone Mode

The `orderBook` executable processes an ITCH 5.0 data file directly from a memory-mapped file. This mode is highly optimized for performance.

1.  **Place your ITCH 5.0 data file in the root of the project directory.** The application is currently hardcoded to look for a file named `07302019.NASDAQ_ITCH50`. You can change this in `src/main.cpp`.

2.  **Run the executable from the `build` directory:**
    ```bash
    ./bin/orderBook
    ```
    The application will process the file and print statistics. On the 2GB test file, **it achieves a processing speed of approximately 2,500,000 messages per second**.

### Client-Server Mode

This mode involves a `server` that reads the ITCH file and streams it to a `client` over UDP.

1.  **Place your ITCH 5.0 data file in the root of the project directory.** The server is hardcoded to look for `07302019.NASDAQ_ITCH50`.

2.  **Start the server:**
    Open a terminal and run the following command from the `build` directory:
    ```bash
    ./bin/server
    ```

3.  **Start the client:**
    Open a second terminal and run the following command from the `build` directory:
    ```bash
    ./bin/client
    ```

**Note on Performance**: The current client-server mode is a proof of concept and is **not** optimized. It sends each small ITCH message in a separate UDP packet, which leads to significant network overhead and very slow performance. To improve this, the protocol should be enhanced to buffer multiple ITCH messages into a single, larger UDP packet that utilizes the maximum possible payload size (MTU).

## Performance Analysis

### Order Book Container

Performance benchmarks were conducted to select the most efficient hash map implementation for the order book. The tests involved processing a 2GB ITCH 5.0 file containing 69,292,047 messages.

The results below show the time taken to process the entire file with different map implementations.

#### With Default Allocator

| Map Implementation                       | Time (ms) |
| ---------------------------------------- | --------- |
| `std::map`                               | 34572     |
| `std::unordered_map`                     | 16537     |
| `absl::flat_hash_map`                    | 10058     |
| `boost::container::flat_map`             | > 100,000 |
| **`boost::unordered::unordered_flat_map`** | **5317**      |
| `boost::unordered::unordered_node_map`   | 10449     |

#### With `std::pmr::monotonic_buffer_resource` Allocator

| Map Implementation                                  | Time (ms) |
| --------------------------------------------------- | --------- |
| `std::pmr::map`                                     | 22136     |
| `std::pmr::unordered_map`                           | 13623     |
| `absl::flat_hash_map` (with pmr)                      | 10252     |
| `boost::container::flat_map` (with pmr)             | > 100,000 |
| **`boost::unordered_flat_map` (with pmr)**            | **5937**      |
| `boost::unordered_node_map` (with pmr)              | 8006      |

Based on these results, `boost::unordered::unordered_flat_map` was chosen as the underlying container for the order map due to its superior performance.

### Message Processing

An investigation was conducted to compare two different approaches for processing ITCH messages:

1.  **Classic Switch:** A standard `switch` statement on the message type character.
2.  **Modern C++:** A "modern" approach using `std::variant`, `std::visit`, and a visitor with `Meta::Overloaded`.

The performance of both methods was found to be nearly identical, with similar branch-miss rates and execution times.

| Method          | Average Time (ms) |
| --------------- | ----------------- |
| Classic Switch  | ~4900 - 5400      |
| Modern C++ Way  | ~4900 - 5300      |

Given the comparable performance, the "Modern C++" approach is used in the codebase for its enhanced type safety and expressiveness.

## Project Structure

```
.
├── CMakeLists.txt              # Main CMake build script.
├── src/
│   ├── main.cpp                # Entry point for the standalone file-processing executable.
│   ├── error.hpp               # Defines a custom error type used with std::expected for error handling.
│   │
│   ├── client/
│   │   └── client.cpp          # Entry point for the network client application.
│   │
│   ├── server/
│   │   └── server.cpp          # Entry point for the network server application.
│   │
│   ├── dataTransfer/
│   │   ├── dataTransferInterface.hpp # Defines concepts (C++20) for the network client/server interface.
│   │   └── unixUdpSocket/
│   │       └── unixUdpSocket.hpp # A specific implementation of the data transfer interface using UDP sockets.
│   │
│   ├── itch50/
│   │   └── itch50.hpp          # Contains the packed struct definitions for all supported ITCH 5.0 messages.
│   │
│   ├── market/
│   │   ├── marketStateInterface.hpp # Defines the concept for the order book interface.
│   │   ├── orderBook.hpp       # The core implementation of the order book and its hierarchical data structures.
│   │   └── processing.hpp      # Logic for parsing ITCH messages and applying them to the order book.
│   │
│   ├── protocol/
│   │   └── protocol.hpp        # Implements the simple request-response network protocol for the client/server mode.
│   │
│   └── util/
│       ├── busyWait.hpp        # (Not currently used) A helper for high-resolution spin-waiting.
│       ├── meta.hpp            # Advanced template metaprogramming helpers, e.g., for std::variant manipulation.
│       ├── mmapFile.hpp        # A utility class for reading files using memory-mapping.
│       ├── monotonicTimer.hpp  # A simple timer for benchmarking sections of code.
│       └── range.hpp           # A simple helper class to track the min/max range of a value.
│
└── test/
    └── ...                     # (Not included in main build) Google Test files for unit testing.
```
