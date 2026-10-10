/*
** EPITECH PROJECT, 2026
** G-ING-500-PAR-5-1-rtype-11 [WSL: Ubuntu]
** File description:
** Packet
*/

#ifndef PACKET_HPP_
#define PACKET_HPP_

#include <vector>
#include <stdint.h>
#include <string>

struct Packet {
    int clientId;
    std::vector<uint8_t> data;
};

template <typename T>
int pushNonEncodedData(std::vector<uint8_t> &data, const T &value); // encode in binary and push to data
std::vector<std::string> decodeData(Packet &packet); // decode from binary


#endif /* !PACKET_HPP_ */
