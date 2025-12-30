#include "OrderBook.h"
#include <ctime>
#include <iostream>
#include <algorithm>

OrderBook::OrderBook(const std::string& symbol) : symbol_(symbol) {}

std::vector<Trade> OrderBook::addOrder(Order& order) {
    if (order.status == OrderStatus::NEW) {
        order.status = OrderStatus::PENDING_RISK; 
        // In this engine, we assume risk is already cleared or ignored for matching logic
        order.status = OrderStatus::ACKNOWLEDGED; // Ready to match
    }

    // Try to match immediately
    std::vector<Trade> trades = matchOrder(order);

    // If order is not fully filled, add remainder to book (unless IOC/FOK - logic simplified here)
    if (order.quantity > order.filledQuantity) {
        // Add to book
        if (order.side == Side::BUY) {
            bids_[order.price].push_back(order);
        } else {
            asks_[order.price].push_back(order);
        }
    }

    return trades;
}

std::vector<Trade> OrderBook::matchOrder(Order& order) {
    std::vector<Trade> trades;

    if (order.side == Side::BUY) {
        // Matching a BUY order against ASKS (lowest price first)
        auto it = asks_.begin();
        while (it != asks_.end() && order.filledQuantity < order.quantity) {
            double askPrice = it->first;
            std::list<Order>& ordersAtPrice = it->second;

            // Check price match
            // If Market order, price doesn't matter (conceptually infinite)
            // If Limit order, buy price must be >= ask price
            if (order.orderType == OrderType::LIMIT && order.price < askPrice) {
                break; // No more matches possible
            }

            // Match against orders at this price level (FIFO)
            auto orderIt = ordersAtPrice.begin();
            while (orderIt != ordersAtPrice.end() && order.filledQuantity < order.quantity) {
                Order& bookOrder = *orderIt;
                
                int remainingQty = order.quantity - order.filledQuantity;
                int bookQty = bookOrder.quantity - bookOrder.filledQuantity;
                int matchQty = std::min(remainingQty, bookQty);

                // Generate Trade
                Trade trade;
                trade.tradeId = "TRD-" + std::to_string(std::time(nullptr)) + "-" + std::to_string(matchQty);
                trade.symbol = symbol_;
                trade.side = Side::BUY; // Taker side
                trade.quantity = matchQty;
                trade.price = askPrice; // Match at maker price
                trade.timestamp = std::time(nullptr);
                trade.orderId = order.orderId;
                trade.counterpartyOrderId = bookOrder.orderId;
                
                trades.push_back(trade);

                // Update orders
                order.filledQuantity += matchQty;
                bookOrder.filledQuantity += matchQty;

                if (bookOrder.filledQuantity >= bookOrder.quantity) {
                     bookOrder.status = OrderStatus::FILLED;
                     orderIt = ordersAtPrice.erase(orderIt); // Remove filled order
                } else {
                    bookOrder.status = OrderStatus::PARTIALLY_FILLED;
                    ++orderIt;
                }
                
                if (order.filledQuantity >= order.quantity) {
                    order.status = OrderStatus::FILLED;
                } else {
                    order.status = OrderStatus::PARTIALLY_FILLED;
                }
            }

            if (ordersAtPrice.empty()) {
                it = asks_.erase(it); // Remove empty price level
            } else {
                ++it;
            }
        }
    } else {
        // Matching a SELL order against BIDS (highest price first)
        auto it = bids_.begin();
        while (it != bids_.end() && order.filledQuantity < order.quantity) {
            double bidPrice = it->first;
            std::list<Order>& ordersAtPrice = it->second;

            if (order.orderType == OrderType::LIMIT && order.price > bidPrice) {
                break; 
            }

            auto orderIt = ordersAtPrice.begin();
            while (orderIt != ordersAtPrice.end() && order.filledQuantity < order.quantity) {
                Order& bookOrder = *orderIt;
                
                int remainingQty = order.quantity - order.filledQuantity;
                int bookQty = bookOrder.quantity - bookOrder.filledQuantity;
                int matchQty = std::min(remainingQty, bookQty);

                Trade trade;
                trade.tradeId = "TRD-" + std::to_string(std::time(nullptr));
                trade.symbol = symbol_;
                trade.side = Side::SELL;
                trade.quantity = matchQty;
                trade.price = bidPrice;
                trade.timestamp = std::time(nullptr);
                trade.orderId = order.orderId;
                trade.counterpartyOrderId = bookOrder.orderId;

                trades.push_back(trade);

                order.filledQuantity += matchQty;
                bookOrder.filledQuantity += matchQty;

                 if (bookOrder.filledQuantity >= bookOrder.quantity) {
                     bookOrder.status = OrderStatus::FILLED;
                     orderIt = ordersAtPrice.erase(orderIt);
                } else {
                    bookOrder.status = OrderStatus::PARTIALLY_FILLED;
                    ++orderIt;
                }

                if (order.filledQuantity >= order.quantity) {
                    order.status = OrderStatus::FILLED;
                } else {
                     order.status = OrderStatus::PARTIALLY_FILLED;
                }
            }

            if (ordersAtPrice.empty()) {
                it = bids_.erase(it);
            } else {
                ++it;
            }
        }
    }
    return trades;
}
