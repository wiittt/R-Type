/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** PacketsQueue
*/

#include "../../include/server/PacketsQueue.hpp"

// Public Push and Pop, calling private
template <typename Packet>
void PacketsQueue<Packet>::pushToInQueue(const Packet &data)
{   
    std::scoped_lock lock(_inMtx);
    pushQueue(QueueType::In, data);
    return;
}

template <typename Packet>
void PacketsQueue<Packet>::pushToOutQueue(const Packet &data)
{
    std::scoped_lock lock(_outMtx);
    pushQueue(QueueType::Out, data);
    return ;
}

template <typename Packet>
std::optional<Packet> PacketsQueue<Packet>::popInQueue()
{
    std::scoped_lock lock(_inMtx);
    auto result = popQueue(QueueType::In);
    return result;
}

template <typename Packet>
std::optional<Packet> PacketsQueue<Packet>::popOutQueue()
{
    std::scoped_lock lock(_outMtx);
    auto result = popQueue(QueueType::Out);
    return result;
}

template <typename Packet>
std::deque<Packet> PacketsQueue<Packet>::popAllInQueue()
{
    std::scoped_lock lock(_inMtx);
    std::deque<Packet> result = popAllQueue(QueueType::In);
    return result;
}

template <typename Packet>
std::deque<Packet> PacketsQueue<Packet>::popAllOutQueue()
{
    std::scoped_lock lock(_outMtx);
    std::deque<Packet> result = popAllQueue(QueueType::Out);
    return result;
}


// Private Push and Pop
template <typename Packet>
void PacketsQueue<Packet>::pushQueue(QueueType type, const Packet &data)
{
    std::deque<Packet> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;

    selectedQueue.push_back(data);
    return;
}

template <typename Packet>
std::optional<Packet> PacketsQueue<Packet>::popQueue(QueueType type)
{
    std::deque<Packet> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;

    if (selectedQueue.empty())
        return std::nullopt;
    Packet packet = std::move(selectedQueue.front());
    selectedQueue.pop_front();
    return packet;
}

template <typename Packet>
std::deque<Packet> PacketsQueue<Packet>::popAllQueue(QueueType type)
{
    std::deque<Packet> &selectedQueue = (type == QueueType::Out) ? _outGoingQueue : _inGoingQueue;
    std::deque<Packet> wholeQueue;

    wholeQueue.swap(selectedQueue);
    return wholeQueue;
}