#ifndef INPUTS_CHECKING_HPP
#define INPUTS_CHECKING_HPP

#include <cstdint>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>
#include <cstring>
#include <sstream>

#ifdef _WIN32
	#include <winsock2.h>
	#include <ws2tcpip.h>
#else
	#include <sstream>
	#include <arpa/inet.h>
#endif

enum InputFlag : uint8_t {
	INPUT_NONE        = 0x00,
	INPUT_JUMP        = 0x01,
	INPUT_FORWARD     = 0x02,
	INPUT_BACKWARD    = 0x04,
	INPUT_LEFT        = 0x08,
	INPUT_RIGHT       = 0x10,
	INPUT_SHOOT       = 0x20,
	INPUT_INTERACT    = 0x40,
	INPUT_SPECIAL     = 0x80
};
 
struct InputPacket {
	uint8_t commandId;
	uint8_t flags;
	uint16_t timestamp;
};

struct PlayerInputAction {
	uint32_t playerId;
	InputPacket packet;
};

std::optional<InputPacket> parseInputPacket(const uint8_t* data, size_t size);

#endif // INPUTS_CHECKING_HPP
