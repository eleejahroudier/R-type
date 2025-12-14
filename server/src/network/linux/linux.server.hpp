/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Linux Server header file
*/

#pragma once

#include "../server.hpp"
#include <array>

namespace network {
    class LinuxServer : public ServerBase {
        public:
            LinuxServer() = default;
            ~LinuxServer() override = default;
            /**
             * @brief Indicates if an external game loop thread is currently running.
             * @return true when the Linux server spawned its own game loop thread; false otherwise.
             */
            bool hasExternalGameLoop() const override { return _gameThreadRunning.load(); }
            /** @brief Handle recovery to lobby after a game ends. */
            void onGameEnded(const std::string& code) override;
        protected:
            /**
             * @brief Create and bind the main UDP socket (may be ephemeral initially).
             * @return true on success, false on failure.
             */
            bool initUdp() override;
            /**
             * @brief Create, bind and listen the main TCP control socket on TCP_PORT.
             * @return true on success, false on failure.
             */
            bool initTcp() override;
            /**
             * @brief Accept and process pending TCP connections in non-blocking mode.
             */
            void handleIncomingTcpImpl() override;
            /**
             * @brief Poll the current UDP socket, read datagrams and dispatch them.
             */
            void handleIncomingDataImpl() override;
            /**
             * @brief Send a small text message to a single client over UDP.
             * @param remote_ep Destination endpoint (IPv4).
             * @param msg Message to send.
             */
            void sendToClientImpl(const sockaddr_in& remote_ep, const std::string& msg) override;
            /**
             * @brief Close all sockets and join any running threads (UDP per-lobby and game loop).
             */
            void cleanupSocketsImpl() override;

            // Helpers to keep code clean and readable
            // UDP initialization pipeline
            /** @brief Create the main UDP socket. */
            bool createUdpSocket();
            /** @brief Configure the main UDP socket (e.g., SO_REUSEADDR). */
            bool configureUdpSocket();
            /** @brief Bind the main UDP socket to the configured address/port. */
            bool bindUdpSocket();
            // TCP initialization pipeline
            /** @brief Create the main TCP socket. */
            bool createTcpSocket();
            /** @brief Configure the main TCP socket (e.g., SO_REUSEADDR). */
            bool configureTcpSocket();
            /** @brief Bind and listen the main TCP socket.
             *  @param backlog Maximum pending connection queue size.
             */
            bool bindAndListenTcpSocket(int backlog = 8);
            // Util
            /** @brief Set a file descriptor in non-blocking mode.
             *  @param fd File descriptor to update.
             *  @return true on success, false otherwise.
             */
            bool setNonBlocking(int fd);

            // TCP handling
            /** @brief Accept a single pending TCP connection if available.
             *  @return true if a client was accepted and processed; false if no more to accept.
             */
            bool acceptPendingTcpConnections();
            /** @brief Read and route a TCP client request to the appropriate handler. */
            void processTcpClient(int clientFd, const sockaddr_in& cliAddr);

            // --- TCP command handlers (split from processTcpClient) ---
            /** @brief Handle 0x01: name registration over TCP. */
            void handleTcpName(int clientFd, const sockaddr_in& cliAddr, const uint8_t* buf, ssize_t n);
            /** @brief Handle 0x02: create lobby; returns code and UDP port. */
            void handleTcpCreate(int clientFd, const sockaddr_in& cliAddr, const uint8_t* buf, ssize_t n);
            /** @brief Handle 0x03: join lobby by code; returns UDP port. */
            void handleTcpJoin(int clientFd, const sockaddr_in& cliAddr, const uint8_t* buf, ssize_t n);
            /** @brief Handle 0x04: start the lobby (creator only). */
            void handleTcpStart(int clientFd, const sockaddr_in& cliAddr, const uint8_t* buf, ssize_t n);

            // --- Lobby UDP helpers ---
            /** @brief Create a per-lobby UDP socket bound to an ephemeral port.
             *  @param outPort Receives the chosen UDP port.
             *  @return The UDP socket fd on success, -1 on error.
             */
            int  createPerLobbyUdpSocket(uint16_t &outPort);
            /** @brief Launch a non-blocking UDP listener thread for the given lobby code. */
            void startLobbyUdpThread(const std::string& code);
            /** @brief Stop and join the per-lobby UDP listener thread for the given lobby code. */
            void stopLobbyUdpThread(const std::string& code);
            /** @brief Loop routine run by per-lobby UDP thread; reads and forwards datagrams. */
            void lobbyUdpLoop(const std::string& code, int fd);

            // --- Small utilities to keep handlers short ---
            /** @brief Parse JOIN payload to extract lobby code and player name.
             *  @return true on success, false if payload is malformed.
             */
            bool parseJoinPayload(const uint8_t* buf, ssize_t n, std::string& outCode, std::string& outName);
            /** @brief Initialize LobbyMeta structure for a new lobby. */
            void setupLobbyMeta(const std::string& code, uint32_t ipKey, int udpFd, uint16_t udpPort);
            /** @brief Send CREATE/JOIN OK response with UDP port and log.
             *  @param isJoin true when responding to JOIN, false when responding to CREATE.
             */
            void respondJoinOk(int clientFd, const sockaddr_in& cliAddr, const std::string& code, uint16_t udpPort, bool isJoin);
            /** @brief Send a simple ASCII error message over TCP. */
            void respondError(int clientFd, const char* msg);
            /** @brief Perform the lobby start sequence and boot the game loop. */
            void performLobbyStart(int clientFd, const std::string& code);

            // UDP handling
            /** @brief Route raw UDP data either to input handling or to text processing. */
            void handleUdpDatagram(char* buffer, ssize_t bytes, const sockaddr_in& remote);
            /** @brief Parse and enqueue a binary input packet (0x06). */
            void handleUdpInputPacket(const sockaddr_in& remote, const uint8_t* data, size_t bytes);
            /** @brief Handle small text messages (e.g., HELLO/LOBBY binding). */
            void handleUdpTextMessage(const sockaddr_in& remote, const char* data, size_t bytes);
            /** @brief Ensure a clientId exists and spawn its player if needed. */
            bool ensureClientAndPlayer(const sockaddr_in& remote, uint32_t& clientId);

            /** @brief Current bind address for the main UDP socket. */
            sockaddr_in _udpBindAddr{};
            /** @brief Bind address for the main TCP socket. */
            sockaddr_in _tcpBindAddr{};
            /** @brief Reusable buffer for UDP datagrams. */
            std::array<char, BUFFER_SIZE> _udpBuffer{};

            /** @brief Background thread running the game update loop. */
            std::thread _gameThread;
            /** @brief Indicates whether the game loop thread is running. */
            std::atomic<bool> _gameThreadRunning{false};
            /** @brief If set, after the game thread stops it should restart the per-lobby UDP thread for this code. */
            std::string _resumeLobbyCode;

            /** @brief Start the background game loop thread if not already running. */
            void startGameThreadIfNeeded();
            /** @brief Game loop routine: process UDP, update world, and sleep ~16ms. */
            void gameThreadLoop();
    };
}