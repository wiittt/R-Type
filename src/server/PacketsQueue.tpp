/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** PacketsQueue
*/

#include "../../include/server/PacketsQueue.hpp"

// Public Push and Pop, calling private
template <typename Packet>
size_t PacketsQueue<Packet>::pushToInQueue(const Packet &data)
{   
    std::scoped_lock lock(_inMtx);
    size_t result = pushQueue(QueueType::In, data);
    return result;
}

template <typename Packet>
size_t PacketsQueue<Packet>::pushToOutQueue(const Packet &data)
{
    std::scoped_lock lock(_outMtx);
    size_t result = pushQueue(QueueType::Out, data);
    return result;
}

template <typename Packet>
Packet PacketsQueue<Packet>::popInQueue()
{
    std::scoped_lock lock(_inMtx);
    Packet result = popQueue(QueueType::In);
    return result;
}

template <typename Packet>
Packet PacketsQueue<Packet>::popOutQueue()
{
    std::scoped_lock lock(_outMtx);
    Packet result = popQueue(QueueType::Out);
    return result;
}


// Private Push and Pop
template <typename Packet>
size_t PacketsQueue<Packet>::pushQueue(QueueType type, const Packet &data)
{
    std::deque<Packet> &selectedQueue = (type == QueueType::Out) ? selectedQueue = _outGoingQueue : _inGoingQueue;

    selectedQueue.push_back(data);
    return SUCCESS;
}

template <typename Packet>
Packet PacketsQueue<Packet>::popQueue(QueueType type)
{
    std::deque<Packet> &selectedQueue = (type == QueueType::Out) ? selectedQueue = _outGoingQueue : _inGoingQueue;

    if (selectedQueue.empty())
        return ERROR;
    selectedQueue.pop_front(data);
    return SUCCESS;

}