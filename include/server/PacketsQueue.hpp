/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** PacketsQueue
*/

#ifndef PACKETSQUEUE_HPP_
#define PACKETSQUEUE_HPP_

#include <mutex>
#include <deque>

constexpr size_t SUCCESS = 0;
constexpr size_t ERROR = 1;

enum class QueueType {
    In,
    Out
};

template <typename Packet>
class PacketsQueue {
    public:
        PacketsQueue() = default;
        ~PacketsQueue() = default;
        size_t pushToInQueue(const Packet &);
        size_t pushToOutQueue(const Packet &);
        Packet popInQueue();
        Packet popOutQueue();

    private:
        std::deque<Packet> _inGoingQueue;
        std::deque<Packet> _outGoingQueue;
        size_t pushQueue(QueueType, const Packet &);
        Packet popQueue(QueueType);
        std::mutex _inMtx;
        std::mutex _outMtx;
};

#include "../../src/server/PacketsQueue.tpp"

#endif /* !PACKETSQUEUE_HPP_ */
