/**
 * @file network.hpp
 * @brief Class declaration used to handle the client network with POSIX/Winsock librairies.
 *
 * This file only contains functions declarations and documentation associated with Client class.
 * All definitions will be in the following file `network.cpp`.
 */

#pragma once

#include <iostream>
#include <iomanip>
#include <cstring>
#include <map>
#include <string>
#include <cstdint>
#include <vector>
#include <algorithm>

#ifdef _WIN32
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <unistd.h>
    #include <errno.h>
#endif

namespace network {

    /**
     * @class Client
     * @brief Handle Client data transmission and reception from the server.
     * 
     * This class create "Client" objects to send datas like inputs to the server.
     * This class can also receive game data from the server.
     */
    class Client {
        public:
            Client();

            /**
             * @brief Initialize network connection to the server.
             * @param ip Server IP address.
             * @param port Server port.
             * @return Returns 1 if this function succeed, 0 otherwise.
             */
            int init(void);

            /**
             * @brief Close the network connection.
             * @return Returns 0 if succeed, 1 otherwise.
             */
            int close(void);

            /**
             * @brief register the client to prepare the client connection to the server.
             * @param ip Server IP address
             * @param port Server port
             * @return Returns 0 if succeed, 1 otherwise.
             */
            int register_client(const std::string &ip, int port);

            /**
             * @brief Perform a TCP handshake to send the player's name before starting UDP game loop.
             * @param name Player name (1..255 bytes UTF-8 recommended)
             * @return 0 on success, 1 on failure (non-fatal for UDP gameplay)
             */
            int tcp_register_name(const std::string &name);

                /**
                 * @brief Request lobby creation over TCP.
                 * Packet: [0x02][nameLen][name]. Response: "LOBBY_CREATED:<code>:<udp_port>".
                 * @param name Player name to register as lobby creator.
                 * @param outCode Receives the generated lobby code.
                 * @param outUdpPort Receives UDP port to use for gameplay.
                 * @return 0 on success, 1 on failure.
                 */
                int tcp_create_game(const std::string &name, std::string &outCode, uint16_t &outUdpPort);

                /**
                 * @brief Join a lobby by code over TCP.
                 * Packet: [0x03][codeLen][code][nameLen][name]. Response: "LOBBY_JOINED:<udp_port>".
                 * @param code Lobby code provided by host.
                 * @param name Player name to register.
                 * @param outUdpPort Receives UDP port to use.
                 * @return 0 on success, 1 on failure.
                 */
                int tcp_join_game(const std::string &code, const std::string &name, uint16_t &outUdpPort);

                /**
                 * @brief Ask server to start the lobby (creator only). Packet: [0x04].
                 * @return 0 on accepted, 1 on failure.
                 */
                int tcp_start_game(const std::string& code);

            /**
             * @brief Sends a test packet to the server.
             */
            void send_test(void);

            /**
             * @brief Send a text UDP message to the server (used for lobby endpoint registration).
             */
            void send_text(const std::string& msg);

            /**
             * @brief Sends player inputs to the server.
             * @param flags Input flag in hexadecimal.
             * @param timestamp Time the key was pressed.
             */
            void send_inputs(uint8_t flags, uint16_t timestamp);

            /**
             * @brief Get data from the server and put it in a buffer.
             * @return Returns the number of received bytes.
             */
            int get_data();
            
            /* GETTERS & SETTERS */

            /**
             * @brief Get the data buffer.
             * @return The buffer pointer.
             */
            uint8_t *getBuffer(void);

            /**
             * @brief Set the player's name to send during the TCP registration handshake.
             * @param name Player's display name (1..255 bytes)
             */
            void setPlayerName(const std::string &name);

            /**
             * @brief Update the server UDP port after TCP lobby negotiation.
             * @param port New UDP port to target for this lobby.
             */
            void setServerUdpPort(uint16_t port);
        private:
        #ifdef _WIN32
            SOCKET _socket = INVALID_SOCKET;   ///< Client socket (on Windows).
            bool _wsaStarted = false;          ///< WSAStartup call.
        #else
            int _socket = -1;                  ///< Client socket (on Linux).
        #endif
            int _port = 0;                     ///< Server UDP port (lobby-specific).
            int _tcpPort = 0;                  ///< Server TCP port (fixed control channel).
            std::string _ip;                   ///< Server IP.
            std::string _playerName;           ///< Player name for TCP registration.
            struct sockaddr_in _serverAddr{};  ///< Server endpoint (IPv4 UDP).
            uint8_t _buffer[1024]{};           ///< Data buffer received from the server.
    };
}
