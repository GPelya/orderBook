#pragma once

#include <tuple>
#include <bit>
#include <span>

#include "itch50/itch50.hpp"
#include "util/meta.hpp"
#include "market/marketStateInterface.hpp"

namespace Market
{
    using namespace Itch50;

    using ItchMessageTypes = std::tuple<
        AddOrder,
        AddOrderMPID,
        OrderExecuted,
        OrderExecutedWithPrice,
        OrderCancel,
        OrderDelete,
        OrderReplace>;

    using ItchMessage = typename Meta::ToPointerVariant<ItchMessageTypes>::type;

    template <typename... Ts>
    ItchMessage getItchMessage(const BaseOrder* ptr, std::tuple<Ts...>) {
        ItchMessage result = std::monostate{};
        ((ptr->messageType == Ts::SIGNATURE ? (result = reinterpret_cast<const Ts*>(ptr), true) : false) || ...);
        return result;
    }

    void classicSwitchProcessing(const BaseOrder* baseOrderPtr, CMarketState auto& marketState)
    {
        const unsigned char messageType = std::byteswap(baseOrderPtr->messageType);

        switch (messageType)
        {
        case AddOrder::SIGNATURE:
            {
                const AddOrder* message = static_cast<const AddOrder*>(baseOrderPtr);
                marketState.add(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->price),
                    std::byteswap(message->stockLocate),
                    std::byteswap(message->buySellIndicator));
            }
            break;
        case AddOrderMPID::SIGNATURE:
            {
                const AddOrderMPID* message = static_cast<const AddOrderMPID*>(baseOrderPtr);
                marketState.add(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->price),
                    std::byteswap(message->stockLocate),
                    std::byteswap(message->buySellIndicator));
            }
            break;
        case OrderExecuted::SIGNATURE:
            {
                const OrderExecuted* message = static_cast<const OrderExecuted*>(baseOrderPtr);
                marketState.executed(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->executedShares));

            }
            break;

        case OrderExecutedWithPrice::SIGNATURE:
            {
                const OrderExecutedWithPrice* message = static_cast<const OrderExecutedWithPrice*>(baseOrderPtr);
                marketState.executed(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->executedShares),
                    std::byteswap(message->executionPrice));
            }
            break;
        case OrderCancel::SIGNATURE:
            {
                const OrderCancel* message = static_cast<const OrderCancel*>(baseOrderPtr);
                marketState.cancel(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->canceledShares));
            }
            break;
        case OrderDelete::SIGNATURE:
            {
                const OrderDelete* message = static_cast<const OrderDelete*>(baseOrderPtr);
                marketState.deleteOrder(std::byteswap(message->orderReference));
            }
            break;
        [[likely]] case OrderReplace::SIGNATURE:
            {
                const OrderReplace* message = static_cast<const OrderReplace*>(baseOrderPtr);
                marketState.replace(
                    std::byteswap(message->originalOrderReference),
                    std::byteswap(message->newOrderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->stockLocate),
                    std::byteswap(message->price));
            }
            break;
        default:
            break;
        }
    }

    void modernWayProcessing(const BaseOrder* baseOrderPtr, CMarketState auto& marketState)
    {
        const auto itchMessage = getItchMessage(baseOrderPtr, ItchMessageTypes{});

        if (std::holds_alternative<const AddOrder*>(itchMessage) && std::get<const AddOrder*>(itchMessage) == nullptr) {
            return;
        }

        std::visit(Meta::Overloaded {
            [&](const AddOrder* message) {
                marketState.add(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->price),
                    std::byteswap(message->stockLocate),
                    message->buySellIndicator);
            },
            [&](const AddOrderMPID* message) {
                marketState.add(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->price),
                    std::byteswap(message->stockLocate),
                    message->buySellIndicator);
            },
            [&](const OrderExecuted* message) {
                marketState.executed(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->executedShares));
            },
            [&](const OrderExecutedWithPrice* message) {
                marketState.executedWithPrice(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->executedShares),
                    std::byteswap(message->executionPrice));
            },
            [&](const OrderCancel* message) {
                marketState.cancel(
                    std::byteswap(message->orderReference),
                    std::byteswap(message->canceledShares)); },
            [&](const OrderDelete* message) {
                marketState.deleteOrder(std::byteswap(message->orderReference));
                },
            [&](const OrderReplace* message) {
                marketState.replace(
                    std::byteswap(message->originalOrderReference),
                    std::byteswap(message->newOrderReference),
                    std::byteswap(message->shares),
                    std::byteswap(message->stockLocate),
                    std::byteswap(message->price));
            },
            [&](const std::monostate) {
            }
        }, itchMessage);
    }

    /*

    *** Count of package: 69'292'047

    F: 923942
    H: 8854
    I: 1067081
    L: 210675
    P: 334761
    Q: 8849
    R: 8849
    S: 3
    U: 6167097
    V: 1
    X: 1178493
    Y: 8913

    *** Classic switch ***
    47,192,661      branch-misses                    #    4.18% of all branches
    73.90%    73.13%  trading  trading               [.] void classicSwitchProcessing ....


    [Timer] Iterate all data: 4904 ms
    [Timer] Iterate all data: 4822 ms
    [Timer] Iterate all data: 4889 ms
    [Timer] Iterate all data: 4929 ms
    [Timer] Iterate all data: 4901 ms
    [Timer] Iterate all data: 4881 ms
    [Timer] Iterate all data: 5280 ms
    [Timer] Iterate all data: 5576 ms
    [Timer] Iterate all data: 5355 ms

    *** Modern way
    47,192,661      branch-misses                    #    4.18% of all branches
    73.61%    72.85%  trading  trading               [.] void modernWayProcessing

    [Timer] Iterate all data: 4921 ms
    [Timer] Iterate all data: 4926 ms
    [Timer] Iterate all data: 4977 ms
    [Timer] Iterate all data: 4970 ms
    [Timer] Iterate all data: 5509 ms
    [Timer] Iterate all data: 5268 ms
    [Timer] Iterate all data: 5283 ms
    */
    static constexpr auto useModernWay = true;


    void processing(std::span<const std::byte> buffer, CMarketState auto& marketState)
    {
        const std::byte* packagePtr = buffer.data() + 2u;
        const BaseOrder* baseOrderPtr = reinterpret_cast<const BaseOrder*>(packagePtr);

        if constexpr (useModernWay)
        {
            modernWayProcessing(baseOrderPtr, marketState);
        }
        else
        {
            classicSwitchProcessing(baseOrderPtr, marketState);
        }
    }
}