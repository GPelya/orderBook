#pragma once

#include <cstdint>

// https://www.nasdaqtrader.com/content/technicalsupport/specifications/dataproducts/NQTVITCHSpecification.pdf

// Data structures from the ITCH v5.0 specification
namespace Itch50
{
    struct [[gnu::packed]] BaseOrder
    {
        char messageType;           // see SIGNATURE
        uint16_t stockLocate;       // stock
        uint16_t trackingNumber;    // inner - dont use
        uint8_t timestamp[6];
    };

    // add new
    struct [[gnu::packed]] AddOrder : BaseOrder{
        static constexpr auto SIGNATURE = 'A';

        uint64_t orderReference;
        char buySellIndicator; // 'B' or 'S'
        uint32_t shares;
        char stock[8];
        uint32_t price;
    };

    // add new with a known owner
    struct [[gnu::packed]] AddOrderMPID : BaseOrder {
        static constexpr auto SIGNATURE = 'F';

        uint64_t orderReference;
        char buySellIndicator; // 'B' or 'S'
        uint32_t shares;
        char stock[8];
        uint32_t price;
        char attribution[4];
    };

    // executed the order
    struct [[gnu::packed]] OrderExecuted : BaseOrder {
        static constexpr auto SIGNATURE = 'E';

        uint64_t orderReference;
        uint32_t executedShares;
        uint64_t matchNumber;
    };

    // executed the order with a different price
    struct [[gnu::packed]] OrderExecutedWithPrice : BaseOrder{
        static constexpr auto SIGNATURE = 'C';

        uint64_t orderReference;
        uint32_t executedShares;
        uint64_t matchNumber;
        char printable;
        uint32_t executionPrice;
    };

    // cancel the order by trader (may be partial cancellation, see canceledShares)
    struct [[gnu::packed]] OrderCancel : BaseOrder {
        static constexpr auto SIGNATURE = 'X';

        uint64_t orderReference;
        uint32_t canceledShares;
    };

    // delete order
    struct [[gnu::packed]] OrderDelete : BaseOrder {
        static constexpr auto SIGNATURE = 'D';

        uint64_t orderReference;
    };

    // remove old add new
    struct [[gnu::packed]] OrderReplace : BaseOrder {
        static constexpr auto SIGNATURE = 'U';

        uint64_t originalOrderReference;
        uint64_t newOrderReference;
        uint32_t shares;
        uint32_t price;
    };
}