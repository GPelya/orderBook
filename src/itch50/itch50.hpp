#pragma once

#include <cstdint>

namespace Itch50
{
    struct [[gnu::packed]] BaseOrder
    {
        char messageType;
        uint16_t stockLocate;
        uint16_t trackingNumber;
        uint8_t timestamp[6];
    };

    struct [[gnu::packed]] AddOrder : BaseOrder{
        static constexpr auto SIGNATURE = 'A';

        uint64_t orderReference;
        char buySellIndicator; // 'B' or 'S'
        uint32_t shares;
        char stock[8];
        uint32_t price;
    };

    struct [[gnu::packed]] AddOrderMPID : BaseOrder {
        static constexpr auto SIGNATURE = 'F';

        uint64_t orderReference;
        char buySellIndicator; // 'B' or 'S'
        uint32_t shares;
        char stock[8];
        uint32_t price;
        char attribution[4];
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
        char printable;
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
}