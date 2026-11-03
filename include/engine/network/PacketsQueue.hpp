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

namespace engine::net {

enum class QueueType {
    In,
    Out
};

// Thread-safe: the network thread and the game thread share it
template <typename PacketType>
class PacketsQueue {
    public:
        PacketsQueue() = default;
        ~PacketsQueue() = default;
        void pushToInQueue(const PacketType &);
        void pushToOutQueue(const PacketType &);
        std::optional<PacketType> popInQueue();
        std::optional<PacketType> popOutQueue();
        std::deque<PacketType> popAllInQueue();
        std::deque<PacketType> popAllOutQueue();

    private:
        std::deque<PacketType> _inGoingQueue;
        std::deque<PacketType> _outGoingQueue;
        void pushQueue(QueueType, const PacketType &);
        std::optional<PacketType> popQueue(QueueType);
        std::deque<PacketType> popAllQueue(QueueType);
        std::mutex _inMtx;
        std::mutex _outMtx;
};

}

#include "engine/network/PacketsQueue.tpp"

#endif /* !PACKETSQUEUE_HPP_ */
