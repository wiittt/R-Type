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
#include <optional>

constexpr size_t QUEUE_SUCCESS = 0;
constexpr size_t QUEUE_ERROR = 1;

enum class QueueType {
    In,
    Out
};

template <typename Packet>
class PacketsQueue {
    public:
        PacketsQueue() = default;
        ~PacketsQueue() = default;
        void pushToInQueue(const Packet &);
        void pushToOutQueue(const Packet &);
        std::optional<Packet> popInQueue();
        std::optional<Packet> popOutQueue();
        std::deque<Packet> popAllInQueue();
        std::deque<Packet> popAllOutQueue();

    private:
        std::deque<Packet> _inGoingQueue;
        std::deque<Packet> _outGoingQueue;
        void pushQueue(QueueType, const Packet &);
        std::optional<Packet> popQueue(QueueType);
        std::deque<Packet> popAllQueue(QueueType);
        std::mutex _inMtx;
        std::mutex _outMtx;
};

#include "../../src/server/PacketsQueue.tpp"

#endif /* !PACKETSQUEUE_HPP_ */
