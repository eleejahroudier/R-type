/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Windows Server header file
*/

#pragma once

#include "../server.hpp"
#include <array>
#include <unordered_map>

#ifdef _WIN32
namespace network {
    class WindowsServer : public ServerBase {
        public:
            WindowsServer() = default;
            ~WindowsServer() override = default;
            bool hasExternalGameLoop() const override { return _gameThreadRunning.load(); }
            void onGameEnded(const std::string& code) override;
        protected:
            bool initUdp() override;
            bool initTcp() override;
            void handleIncomingTcpImpl() override;
            void handleIncomingDataImpl() override;
            void sendToClientImpl(const sockaddr_in& remote_ep, const std::string& msg) override;
            void cleanupSocketsImpl() override;

            // Helpers similar to Linux implementation
            bool setNonBlocking(SOCKET s);

            // TCP handling
            bool acceptPendingTcpConnections();
            void processTcpClient(SOCKET client, const sockaddr_in& cliAddr);
            void handleTcpName(SOCKET client, const sockaddr_in& cliAddr, const uint8_t* buf, int n);
            void handleTcpCreate(SOCKET client, const sockaddr_in& cliAddr, const uint8_t* buf, int n);
            void handleTcpJoin(SOCKET client, const sockaddr_in& cliAddr, const uint8_t* buf, int n);
            void handleTcpStart(SOCKET client, const sockaddr_in& cliAddr, const uint8_t* buf, int n);
            bool parseJoinPayload(const uint8_t* buf, int n, std::string& outCode, std::string& outName);
            void respondJoinOk(SOCKET client, const sockaddr_in& cliAddr, const std::string& code, uint16_t udpPort, bool isJoin);
            void respondError(SOCKET client, const char* msg);
            void performLobbyStart(SOCKET client, const std::string& code);
            void setupLobbyMeta(const std::string& code, uint32_t ipKey, SOCKET udpSock, uint16_t udpPort);

            // Per-lobby UDP
            SOCKET createPerLobbyUdpSocket(uint16_t &outPort);
            void startLobbyUdpThread(const std::string& code);
            void stopLobbyUdpThread(const std::string& code);
            void lobbyUdpLoop(const std::string& code, SOCKET sock);

            // UDP processing
            void handleUdpDatagram(char* buffer, int bytes, const sockaddr_in& remote);
            void handleUdpInputPacket(const sockaddr_in& remote, const uint8_t* data, size_t bytes);
            void handleUdpTextMessage(const sockaddr_in& remote, const char* data, size_t bytes);
            bool ensureClientAndPlayer(const sockaddr_in& remote, uint32_t& clientId);

            // Windows-specific holders mirroring Linux design
            sockaddr_in _udpBindAddr{};
            sockaddr_in _tcpBindAddr{};
            std::array<char, BUFFER_SIZE> _udpBuffer{};
            std::thread _gameThread;
            std::atomic<bool> _gameThreadRunning{false};
            std::string _resumeLobbyCode;
            void startGameThreadIfNeeded();
            void gameThreadLoop();

            // Track SOCKETs for lobby UDP (since ServerBase stores fd as int)
            std::unordered_map<std::string, SOCKET> _lobbyUdpSockets; // code -> SOCKET
    };
}
#endif
