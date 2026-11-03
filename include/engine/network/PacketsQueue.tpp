/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** PacketsQueue template implementation (included by PacketsQueue.hpp)
*/

#pragma once

#include "engine/network/PacketsQueue.hpp"

namespace engine::net {

// Public Push and Pop, calling private
template <typename PacketType>
void PacketsQueue<PacketType>::pushToInQueue(const PacketType &data)
{
    std::scoped_lock lock(_inMtx);
    pushQueue(QueueType::In, data);
    return;
}

template <typename PacketType>
void PacketsQueue<PacketType>::pushToOutQueue(const PacketType &data)
{
    std::scoped_lock lock(_outMtx);
    pushQueue(QueueType::Out, data);
    return ;
}

template <typename PacketType>
std::optional<PacketType> PacketsQueue<PacketType>::popInQueue()
{
    std::scoped_lock lock(_inMtx);
    auto result = popQueue(QueueType::In);
    return result;
}

template <typename PacketType>
std::optional<PacketType> PacketsQueue<PacketType>::popOutQueue()
{
    std::scoped_lock lock(_outMtx);
    auto result = popQueue(QueueType::Out);
    return result;
}

template <typename PacketType>
std::deque<PacketType> PacketsQueue<PacketType>::popAllInQueue()
{
    std::scoped_lock lock(_inMtx);
    std::deque<PacketType> result = popAllQueue(QueueType::In);
    return result;
}

template <typename PacketType>
std::deque<PacketType> PacketsQueue<PacketType>::popAllOutQueue()
{
    std::scoped_lock lock(_outMtx);
    std::deque<PacketType> result = popAllQueue(QueueType::Out);
    return result;
}


// Private Push and Pop
template <typename PacketType>
void PacketsQueue<PacketType>::pushQueue(QueueType type, const PacketType &data)
{
    std::deque<PacketType> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;

    selectedQueue.push_back(data);
    return;
}

template <typename PacketType>
std::optional<PacketType> PacketsQueue<PacketType>::popQueue(QueueType type)
{
    std::deque<PacketType> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;

    if (selectedQueue.empty())
        return std::nullopt;
    PacketType packet = std::move(selectedQueue.front());
    selectedQueue.pop_front();
    return packet;
}

template <typename PacketType>
std::deque<PacketType> PacketsQueue<PacketType>::popAllQueue(QueueType type)
{
    std::deque<PacketType> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;
    std::deque<PacketType> wholeQueue;

    wholeQueue.swap(selectedQueue);
    return wholeQueue;
}

}
