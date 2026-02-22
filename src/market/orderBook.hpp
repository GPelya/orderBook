#pragma once

#include <vector>

#include "market/marketStateInterface.hpp"
#include "util/range.hpp"

#include <boost/unordered/unordered_flat_map.hpp>
#include <boost/unordered/unordered_node_map.hpp>
#include <boost/intrusive/set.hpp>

namespace Market
{
    //Order book save all information about stock, priceLevels and orders (with shares)
    struct OrderBook
    {
    private:
        using OrderReference = uint64_t;
        using Shares = uint32_t;
        using Price = uint32_t;
        using StockLocate = uint16_t;
        using BuySellIndicator = char;

        // Amount of shares
        using Volume = uint64_t;

        struct Order
        {
            Shares shares;
            Price price;
            StockLocate stockLocate;
            BuySellIndicator buySellIndicator;
        };

        static constexpr char BUY_INDICATOR = 'B';
        static constexpr char SELL_INDICATOR = 'B';

        // OrderBook info (Ask/Bid price levels, current Ask/Bid volume, last Ask/Bid price) for one stock
        struct Stock
        {
            // Info for a price level of a stock
            struct PriceLevel : boost::intrusive::set_base_hook<>
            {
                PriceLevel()
                {
                    // Reserve 10 items (to avid frequently allocations)
                    orderQueue.reserve(10zu);
                }

                // Price levels must be ordered
                bool operator<(const PriceLevel& priceLevel) const
                {
                    return price < priceLevel.price;
                }

                using OrderQueue = std::vector<OrderReference>;

                // Array of orders on this price level (new orders are added at the and of this array)
                OrderQueue orderQueue;

                // Amount actual (not deleted) orders on this price level
                size_t activeCount = 0;

                // Price value of this level
                Price price;
            };

            // Type for unordered_node_map of PriceLevel, so all PriceLevels object are immovable! We can use it in intrusive collections.
            using PriceLevelMap = boost::unordered::unordered_node_map<Price, PriceLevel>;

            //  Type for intrusive set of PriceLevel objects to order them by price
            using PriceLevelSet = boost::intrusive::set<PriceLevel, boost::intrusive::constant_time_size<true>>;

            // Map of PriceLevel objects by price
            PriceLevelMap priceLevelMap;

            // Ask set of PriceLevel objects by price
            PriceLevelSet priceAskLevelSet;

            // Bid set of PriceLevel objects by price
            PriceLevelSet priceBidLevelSet;

            // Update current volume, adding is true if we add the order, otherwise false
            void updateCurrentVolume(const Order& order, bool adding)
            {
                if(order.buySellIndicator == BUY_INDICATOR)
                {
                    currentBidVolume += (adding ? order.shares : -order.shares);
                }else if (order.buySellIndicator == 'S')
                {
                    currentAskVolume += (adding ? order.shares : -order.shares);
                }
            }

            // Update last price, adding is true if we add the order, otherwise false
            void updateLastPrice(const Order& order, Price price)
            {
                if(order.buySellIndicator == BUY_INDICATOR)
                {
                    lastBidPrice += price;
                }else if (order.buySellIndicator == SELL_INDICATOR)
                {
                    lastAskPrice += price;
                }
            }

            Volume currentAskVolume = 0u;
            Volume currentBidVolume = 0u;

            Price lastAskPrice = 0u;
            Price lastBidPrice = 0u;
        };

        using OrderMap = boost::unordered::unordered_flat_map<OrderReference, Order>;
        using StockMap = boost::unordered::unordered_node_map<StockLocate, Stock>;

    public:
        OrderBook()
        {
            // there is a regression of performance with such pre allocation!
            // m_orderMap.reserve(10'000'000);
        }

        // Ad new order
        void add(uint64_t orderReference, uint32_t shares, uint32_t price, uint16_t stockLocate, char buySellIndicator)
        {
            auto& stock = m_stockMap[stockLocate];

            auto [priceLevelIt, priceLevelInserted] = stock.priceLevelMap.try_emplace(price);
            auto& priceLevel = priceLevelIt->second;
            if (priceLevelInserted) {
                priceLevel.price = price;

                // new priceLevel ...

                // insertion to the set is too slow (-43%)
                // need to remove it !
                // max amount priceLevels in one stock is 4470

                if (buySellIndicator == BUY_INDICATOR)
                {
                   stock.priceBidLevelSet.insert(priceLevel);
                }
                else if (buySellIndicator == SELL_INDICATOR)
                {
                    stock.priceAskLevelSet.insert(priceLevel);
                }
            }

            // add the orderReference to orderQueue of the priceLevel
            priceLevel.orderQueue.push_back(orderReference);

            // Increment amount of active order in this priceLevel
            priceLevel.activeCount++;

            auto [orderIt, orderInserted] = m_orderMap.try_emplace(orderReference, Order{
                .shares = shares,
                .price = price,
                .stockLocate = stockLocate,
                .buySellIndicator = buySellIndicator
                });

            stock.updateCurrentVolume(orderIt->second, true);

            stat();
        }

        void executed(uint64_t orderReference,  uint32_t executedShares)
        {
            const auto it = m_orderMap.find(orderReference);
            if (it != std::end(m_orderMap))
            {
                if (it->second.shares >= executedShares)
                {
                    // increment shares
                    it->second.shares -= executedShares;

                    // update the stock aggregate data
                    auto& stock = m_stockMap[it->second.stockLocate];
                    stock.updateCurrentVolume(it->second, false);
                    stock.updateLastPrice(it->second, it->second.price);
                }
                else
                {
                    std::cout << "[Executed] Order shares is too small, id: " << orderReference << "\n";
                }

                if (it->second.shares == 0)
                {
                    removeOrder(orderReference, it->second);
                }
            }
            else
            {
                std::cout << "[Executed] Order is not found, id: " << orderReference << "\n";
            }

            stat();
        }

        // Executed order by specific order
        void executedWithPrice(uint64_t orderReference,  uint32_t executedShares, uint32_t executionPrice)
        {
            const auto it = m_orderMap.find(orderReference);
            if (it != std::end(m_orderMap))
            {
                if (it->second.shares >= executedShares)
                {
                    // increment shares
                    it->second.shares -= executedShares;

                    // update the stock aggregate data
                    auto& stock = m_stockMap[it->second.stockLocate];
                    stock.updateCurrentVolume(it->second, false);
                    stock.updateLastPrice(it->second, executionPrice);
                }
                else
                {
                    std::cout << "[ExecutedWithPrice] Order shares is too small, id: " << orderReference << "\n";
                }

                if (it->second.shares == 0)
                {
                    removeOrder(orderReference, it->second);
                }
            }
            else
            {
                std::cout << "[Executed] Order is not found, id: " << orderReference << "\n";
            }

            stat();
        }

        void cancel(uint64_t orderReference,  uint32_t canceledShares)
        {
            const auto it = m_orderMap.find(orderReference);
            if (it != std::end(m_orderMap))
            {
                if (it->second.shares >= canceledShares)
                {
                    // increment shares
                    it->second.shares -= canceledShares;

                    // update the stock aggregate data
                    auto& stock = m_stockMap[it->second.stockLocate];
                    stock.updateCurrentVolume(it->second, false);
                }
                else
                {
                    std::cout << "[Cancel] Order shares is too small, id: " << orderReference << "\n";
                }

                if (it->second.shares == 0)
                {
                    removeOrder(orderReference, it->second);
                }
            }
            else
            {
                std::cout << "[Cancel] Order is not found, id: " << orderReference << "\n";
            }


            stat();
        }

        void deleteOrder(uint64_t orderReference)
        {
            const auto it = m_orderMap.find(orderReference);
            if (it != std::end(m_orderMap))
            {
                // update the stock aggregate data
                auto& stock = m_stockMap[it->second.stockLocate];
                stock.updateCurrentVolume(it->second, false);

                removeOrder(orderReference, it->second);
            }
            else
            {
                std::cout << "[Delete] Order is not found, id: " << orderReference << "\n";
            }

            stat();
        }

        void replace(uint64_t originalOrderReference, uint64_t newOrderReference, uint32_t shares, uint16_t stockLocate, uint32_t price)
        {
            const auto it = m_orderMap.find(originalOrderReference);
            if (it != std::end(m_orderMap))
            {
                Order oldOrder = it->second;
                removeOrder(originalOrderReference, it->second);

                add(newOrderReference, shares, price, stockLocate, oldOrder.buySellIndicator);
            }
            else
            {
                std::cout << "[Replace] Order is not found, id: " << originalOrderReference << "\n";
            }
        }

        auto getMaxMapSize()
        {
            return m_mapSizeRange.max;
        }

    private:

        void removeOrder(uint64_t orderReference, const Order& order)
        {
            auto& stock = m_stockMap[order.stockLocate];
            auto& priceLevel = stock.priceLevelMap[order.price];

            // Decrement activeCount on the price level
            if (priceLevel.activeCount > 0)
            {
                priceLevel.activeCount--;
            }else
            {
                std::cout << "[Remove] The priceLevel already is empty, id: " << orderReference << "\n";
            }

            if (priceLevel.activeCount == 0)
            {
                // the deleting order is critical !
                if (order.buySellIndicator == BUY_INDICATOR)
                {
                    stock.priceBidLevelSet.erase(stock.priceBidLevelSet.iterator_to(priceLevel));
                }
                else if (order.buySellIndicator == SELL_INDICATOR)
                {
                    stock.priceAskLevelSet.erase(stock.priceAskLevelSet.iterator_to(priceLevel));
                }

                // Remove the priceLevel
                stock.priceLevelMap.erase(order.price);

                // If the stock does not contain any priceLevels remove the stock also.
                if (stock.priceLevelMap.size() == 0)
                {
                    m_stockMap.erase(order.stockLocate);
                }
            }
            else
            {
                // Compress orderQueue. If more than a third - already removed orders
                if (priceLevel.orderQueue.size() > priceLevel.activeCount * 3u)
                {
                    using OrderQueue = Stock::PriceLevel::OrderQueue;
                    OrderQueue newOrderQueue;
                    newOrderQueue.reserve(priceLevel.orderQueue.size());
                    std::copy_if(priceLevel.orderQueue.begin(), priceLevel.orderQueue.end(),
                        std::back_inserter(newOrderQueue), [&](auto id)
                        {
                            // if such order is exist, copy it to the new array
                            return m_stockMap.contains(id);
                        });
                    // swap new to old arrays.
                    newOrderQueue.swap(priceLevel.orderQueue);
                }
            }

            m_orderMap.erase(orderReference);

            stat();
        }

        OrderBook(OrderBook&) = delete;

        // Collect statistic
        void stat()
        {
            // max of OrderMap size
            m_mapSizeRange.update(m_orderMap.size());
        }

        // Statistic of OrderMap size
        Range<> m_mapSizeRange;

        // Stock map by stock locate
        StockMap m_stockMap;

        // Order map by order reference
        OrderMap m_orderMap;
    };
}
