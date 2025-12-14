
#include "inputs_checking.hpp"

/**
 * @brief Parse an InputPacket from a raw network buffer.
 * @param data Pointer to the byte buffer containing the packet.
 * @param size Number of bytes available in the buffer.
 * @return std::optional<InputPacket> Parsed packet on success, std::nullopt otherwise.
 * @retval std::nullopt If data is null, size < 4, or the commandId does not equal 0x06.
*/
std::optional<InputPacket> parseInputPacket(const uint8_t* data, std::size_t size) {
    if (!data || size < 4) {
        return std::nullopt;
    }
    InputPacket pkt{};
    pkt.commandId = data[0];
    if (pkt.commandId != 0x06) {
        return std::nullopt;
    }
    pkt.flags = data[1];
    uint16_t netTs;
    std::memcpy(&netTs, data + 2, sizeof(uint16_t));
    pkt.timestamp = ntohs(netTs);
    return pkt;
}
