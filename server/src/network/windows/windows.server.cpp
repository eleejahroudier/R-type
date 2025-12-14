/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Windows Server class implementation file
*/

#ifdef _WIN32
#include "windows.server.hpp"
#include <iostream>
#include <random>
#include <cstring>
#include <vector>
#include <array>
#include <chrono>
#include <thread>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mstcpip.h>

#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

using namespace network;

static std::string gen_lobby_code(size_t len = 6)
{
    static const char* alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<size_t> dist(0, std::strlen(alphabet) - 1);
    std::string out;

    out.reserve(len);
    for (size_t i = 0; i < len; ++i)
        out.push_back(alphabet[dist(rng)]);
    return out;
}

static bool initUdpAddr(SOCKET sock, uint16_t port)
{
    sockaddr_in addr{};
    u_long mode = 1;

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(sock, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "bind() failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (ioctlsocket(sock, FIONBIO, &mode) != 0) {
        std::cerr << "ioctlsocket(FIONBIO) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    return true;
}

bool WindowsServer::initUdp()
{
    BOOL opt = TRUE;

    socket = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (socket == INVALID_SOCKET) {
        std::cerr << "socket() failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    {
        DWORD bytesReturned = 0;
        BOOL newBehavior = FALSE;
        WSAIoctl(socket, SIO_UDP_CONNRESET, &newBehavior, sizeof(newBehavior), nullptr, 0, &bytesReturned, nullptr, nullptr);
    }
    if (setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt)) != 0) {
        std::cerr << "setsockopt(SO_REUSEADDR) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (!initUdpAddr(socket, PORT))
        return false;
    return true;
}

static bool initTcpAddr(SOCKET sock, uint16_t tcpPort)
{
    sockaddr_in addrTcp{};
    u_long modeTcp = 1;

    addrTcp.sin_family = AF_INET;
    addrTcp.sin_port = htons(tcpPort);
    addrTcp.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(sock, reinterpret_cast<const sockaddr*>(&addrTcp), sizeof(addrTcp)) != 0) {
        std::cerr << "bind(TCP) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (::listen(sock, 8) != 0) {
        std::cerr << "listen(TCP) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (ioctlsocket(sock, FIONBIO, &modeTcp) != 0) {
        std::cerr << "ioctlsocket(TCP FIONBIO) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    return true;
}

bool WindowsServer::initTcp()
{
    BOOL opt = TRUE;

    tcpSocket = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (tcpSocket == INVALID_SOCKET) {
        std::cerr << "socket(TCP) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (setsockopt(tcpSocket, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt)) != 0) {
        std::cerr << "setsockopt(TCP SO_REUSEADDR) failed: " << WSAGetLastError() << std::endl;
        return false;
    }
    if (!initTcpAddr(tcpSocket, TCP_PORT))
        return false;
    return true;
}

void WindowsServer::handleIncomingTcpImpl()
{
    for (;;) {
        sockaddr_in cli{};
        int len = sizeof(cli);
        SOCKET clientFd = ::accept(tcpSocket, reinterpret_cast<sockaddr*>(&cli), &len);
        if (clientFd == INVALID_SOCKET) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK)
                break;
            std::cerr << "accept(TCP) failed: " << err << std::endl;
            break;
        }
        processTcpClient(clientFd, cli);
    }
}

void WindowsServer::handleIncomingDataImpl()
{
    for (;;) {
        sockaddr_in remote_ep{};
        int addrlen = sizeof(remote_ep);
        int bytes = ::recvfrom(socket, _udpBuffer.data(), (int)(BUFFER_SIZE - 1), 0, reinterpret_cast<sockaddr*>(&remote_ep), &addrlen);
        if (bytes == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK)
                break;
            if (err == WSAECONNRESET)
                continue;
            std::cerr << "recvfrom failed: " << err << std::endl;
            break;
        }
        if (bytes == 0)
            continue;
        handleUdpDatagram(_udpBuffer.data(), bytes, remote_ep);
    }
}

void WindowsServer::sendToClientImpl(const sockaddr_in& remote_ep, const std::string& msg)
{
    ::sendto(socket, msg.data(), (int)msg.size(), 0, reinterpret_cast<const sockaddr*>(&remote_ep), sizeof(remote_ep));
}

void WindowsServer::cleanupSocketsImpl()
{
    _gameThreadRunning.store(false);
    if (_gameThread.joinable())
        _gameThread.join();
    for (auto &kv : lobbies) {
        auto &lm = kv.second;
        lm.udpThreadRunning.store(false);
        if (lm.udpThread.joinable())
            lm.udpThread.join();
    }
    for (auto &kv : _lobbyUdpSockets) {
        if (kv.second != INVALID_SOCKET && kv.second != socket)
            ::closesocket(kv.second);
    }
    _lobbyUdpSockets.clear();
    if (socket != INVALID_SOCKET) {
        ::closesocket(socket);
        socket = INVALID_SOCKET;
    }
    if (tcpSocket != INVALID_SOCKET) {
        ::closesocket(tcpSocket);
        tcpSocket = INVALID_SOCKET;
    }
}

bool WindowsServer::setNonBlocking(SOCKET s)
{
    u_long mode = 1;

    return (ioctlsocket(s, FIONBIO, &mode) == 0);
}

bool WindowsServer::acceptPendingTcpConnections()
{
    sockaddr_in cli{};
    int len = sizeof(cli);
    SOCKET cfd = ::accept(tcpSocket, reinterpret_cast<sockaddr*>(&cli), &len);
    int err = 0;

    if (cfd == INVALID_SOCKET) {
        err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK)
            return false;
        std::cerr << "accept TCP failed: " << err << std::endl;
        return false;
    }
    processTcpClient(cfd, cli);
    return true;
}

void WindowsServer::processTcpClient(SOCKET client, const sockaddr_in& cliAddr)
{
    char buf[512];
    int n = ::recv(client, buf, sizeof(buf), 0);

    if (n <= 0) {
        ::closesocket(client);
        return;
    }
    switch (static_cast<uint8_t>(buf[0])) {
        case 0x01:
            handleTcpName(client, cliAddr, reinterpret_cast<const uint8_t*>(buf), n);
            break;
        case 0x02:
            handleTcpCreate(client, cliAddr, reinterpret_cast<const uint8_t*>(buf), n);
            break;
        case 0x03:
            handleTcpJoin(client, cliAddr, reinterpret_cast<const uint8_t*>(buf), n);
            break;
        case 0x04:
            handleTcpStart(client, cliAddr, reinterpret_cast<const uint8_t*>(buf), n);
            break;
        default:
            break;
    }
    ::closesocket(client);
}

void WindowsServer::handleTcpName(SOCKET, const sockaddr_in& cli, const uint8_t* buf, int n)
{
    uint8_t nameLen = 0;
    uint32_t ipKey = 0;
    std::string name;
    char addrBuf[INET_ADDRSTRLEN] = {0};

    if (n < 2)
        return;
    nameLen = buf[1];
    if (2 + nameLen > n)
        return;
    name.assign(reinterpret_cast<const char*>(buf + 2), reinterpret_cast<const char*>(buf + 2 + nameLen));
    ipKey = cli.sin_addr.s_addr;
    pendingNamesByIp[ipKey].push_back(name);
    inet_ntop(AF_INET, &cli.sin_addr, addrBuf, sizeof(addrBuf));
    std::cout << "[TCP] Registered name for IP " << addrBuf << ": " << name << std::endl;
}

void WindowsServer::setupLobbyMeta(const std::string& code, uint32_t ipKey, SOCKET udpSock, uint16_t udpPort)
{
    auto &lm = lobbies[code];

    lm.creatorIp = ipKey;
    lm.started = false;
    lm.udpFd = -1;
    lm.udpPort = udpPort;
    _lobbyUdpSockets[code] = udpSock;
}

SOCKET WindowsServer::createPerLobbyUdpSocket(uint16_t &outPort)
{
    SOCKET s = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    BOOL opt = TRUE;
    sockaddr_in addr{};

    if (s == INVALID_SOCKET) {
        std::cerr << "socket per-lobby failed: " << WSAGetLastError() << std::endl;
        return INVALID_SOCKET;
    }
    {
        DWORD bytesReturned = 0;
        BOOL newBehavior = FALSE;
        WSAIoctl(s, SIO_UDP_CONNRESET, &newBehavior, sizeof(newBehavior), nullptr, 0, &bytesReturned, nullptr, nullptr);
    }
    if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt)) != 0) {
        std::cerr << "setsockopt per-lobby failed: " << WSAGetLastError() << std::endl;
        ::closesocket(s);
        return INVALID_SOCKET;
    }
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(0);
    if (::bind(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "bind per-lobby failed: " << WSAGetLastError() << std::endl;
        ::closesocket(s);
        return INVALID_SOCKET;
    }
    int alen = sizeof(addr);
    if (::getsockname(s, reinterpret_cast<sockaddr*>(&addr), &alen) == 0) {
        outPort = ntohs(addr.sin_port);
    } else {
        std::cerr << "getsockname per-lobby failed: " << WSAGetLastError() << std::endl;
        ::closesocket(s);
        return INVALID_SOCKET;
    }
    if (!setNonBlocking(s)) {
        std::cerr << "ioctlsocket per-lobby failed: " << WSAGetLastError() << std::endl;
        ::closesocket(s);
        return INVALID_SOCKET;
    }
    return s;
}

void WindowsServer::startLobbyUdpThread(const std::string& code)
{
    auto it = lobbies.find(code);
    if (it == lobbies.end()) return;
    auto &lm = it->second;
    auto itSock = _lobbyUdpSockets.find(code);
    if (itSock == _lobbyUdpSockets.end()) return;
    lm.udpThreadRunning.store(true);
    SOCKET s = itSock->second;
    lm.udpThread = std::thread([this, code, s]() {
        lobbyUdpLoop(code, s);
    });
}

void WindowsServer::stopLobbyUdpThread(const std::string& code)
{
    auto it = lobbies.find(code);
    if (it == lobbies.end()) return;
    auto &lm = it->second;
    if (lm.udpThreadRunning.load()) {
        lm.udpThreadRunning.store(false);
        if (lm.udpThread.joinable()) lm.udpThread.join();
    }
}

void WindowsServer::lobbyUdpLoop(const std::string& code, SOCKET sock)
{
    sockaddr_in remote_ep{};
    int addrlen = sizeof(remote_ep);
    auto lastCheck = std::chrono::steady_clock::now();
    for (;;) {
        if (!lobbies[code].udpThreadRunning.load())
            break;
        addrlen = sizeof(remote_ep);
        int bytes = ::recvfrom(sock, _udpBuffer.data(), (int)(BUFFER_SIZE - 1), 0, reinterpret_cast<sockaddr*>(&remote_ep), &addrlen);
        if (bytes == SOCKET_ERROR) {
            int err = WSAGetLastError();
            if (err == WSAEWOULDBLOCK) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                auto now = std::chrono::steady_clock::now();
                if (now - lastCheck > std::chrono::milliseconds(500)) {
                    checkClientTimeouts();
                    lastCheck = now;
                }
                continue;
            }
            if (err == WSAECONNRESET)
                continue;
            std::cerr << "recvfrom per-lobby failed: " << err << std::endl;
            break;
        }
        if (bytes == 0) continue;
        handleUdpDatagram(_udpBuffer.data(), bytes, remote_ep);
        auto now = std::chrono::steady_clock::now();
        if (now - lastCheck > std::chrono::milliseconds(500)) {
            checkClientTimeouts();
            lastCheck = now;
        }
    }
}

void WindowsServer::handleTcpCreate(SOCKET client, const sockaddr_in& cli, const uint8_t* buf, int n)
{
    if (n < 2) return;
    uint8_t nameLen = buf[1];
    if (2 + nameLen > n) return;
    std::string name(reinterpret_cast<const char*>(buf + 2), reinterpret_cast<const char*>(buf + 2 + nameLen));
    uint32_t ipKey = cli.sin_addr.s_addr;
    std::string code;
    uint16_t udpPort = 0;
    SOCKET lSock = INVALID_SOCKET;

    do {
        code = gen_lobby_code();
    } while (lobbies.find(code) != lobbies.end());
    lSock = createPerLobbyUdpSocket(udpPort);
    if (lSock == INVALID_SOCKET) {
        respondError(client, "ERROR:INTERNAL");
        return;
    }
    setupLobbyMeta(code, ipKey, lSock, udpPort);
    startLobbyUdpThread(code);
    lobbyByIp[ipKey] = code;
    respondJoinOk(client, cli, code, udpPort, false);
}

bool WindowsServer::parseJoinPayload(const uint8_t* buf, int n, std::string& outCode, std::string& outName)
{
    size_t off = 1;
    uint8_t codeLen = 0;
    uint8_t nameLen = 0;

    if (n < 3)
        return false;
    codeLen = buf[off++];
    if (off + codeLen + 1 > static_cast<size_t>(n))
        return false;
    outCode.assign(reinterpret_cast<const char*>(buf + off), reinterpret_cast<const char*>(buf + off + codeLen));
    off += codeLen;
    nameLen = buf[off++];
    if (off + nameLen > static_cast<size_t>(n))
        return false;
    outName.assign(reinterpret_cast<const char*>(buf + off), reinterpret_cast<const char*>(buf + off + nameLen));
    return true;
}

void WindowsServer::respondJoinOk(SOCKET client, const sockaddr_in& cli, const std::string& code, uint16_t udpPort, bool isJoin)
{
    std::string reply = isJoin
        ? (std::string("LOBBY_JOINED:") + std::to_string(udpPort))
        : (std::string("LOBBY_CREATED:") + code + ":" + std::to_string(udpPort));
    char ipbuf[INET_ADDRSTRLEN]{};

    ::send(client, reply.c_str(), static_cast<int>(reply.size()), 0);
    inet_ntop(AF_INET, &cli.sin_addr, ipbuf, sizeof(ipbuf));
    if (isJoin)
        std::cout << "[TCP] Client " << ipbuf << " joined lobby code=" << code << " udp_port=" << udpPort << std::endl;
    else
        std::cout << "[TCP] Lobby created code=" << code << " udp_port=" << udpPort << " by " << ipbuf << std::endl;
}

void WindowsServer::respondError(SOCKET client, const char* msg)
{
    ::send(client, msg, static_cast<int>(std::strlen(msg)), 0);
}

void WindowsServer::handleTcpJoin(SOCKET client, const sockaddr_in& cli, const uint8_t* buf, int n)
{
    std::string code, name;
    uint32_t ipKey = cli.sin_addr.s_addr;

    if (!parseJoinPayload(buf, n, code, name)) {
        respondError(client, "ERROR:INVALID_PAYLOAD");
        return;
    }
    auto it = lobbies.find(code);
    if (it != lobbies.end()) {
        lobbyByIp[ipKey] = code;
        respondJoinOk(client, cli, code, it->second.udpPort, true);
    } else
        respondError(client, "ERROR:INVALID_CODE");
}

void WindowsServer::performLobbyStart(SOCKET client, const std::string& code)
{
    auto itLobby = lobbies.find(code);
    SOCKET newSock = INVALID_SOCKET;

    if (itLobby == lobbies.end()) {
        respondError(client, "ERROR:NOT_AUTHORIZED");
        return;
    }
    auto &lm = itLobby->second;
    lm.started = true;
    currentLobbyCode = code;
    stopLobbyUdpThread(code);
    if (_gameThread.joinable()) {
        if (std::this_thread::get_id() != _gameThread.get_id())
            _gameThread.join();
    }
    auto itSock = _lobbyUdpSockets.find(code);
    if (itSock != _lobbyUdpSockets.end())
        newSock = itSock->second;
    if (socket != INVALID_SOCKET && socket != newSock)
        ::closesocket(socket);
    socket = newSock;
    _udpBindAddr = {};
    _udpBindAddr.sin_family = AF_INET;
    _udpBindAddr.sin_port = htons(lm.udpPort);
    _udpBindAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    udpEnabled = true;
    currentGameStart = std::chrono::steady_clock::now();
    ::send(client, "GAME_STARTED", static_cast<int>(std::strlen("GAME_STARTED")), 0);
    startGameThreadIfNeeded();
    std::cout << "[TCP] Lobby started by creator code=" << currentLobbyCode << std::endl;
}

void WindowsServer::handleTcpStart(SOCKET client, const sockaddr_in& cli, const uint8_t* buf, int n)
{
    size_t off = 1;
    uint8_t codeLen = 0;
    std::string code;
    uint32_t ipKey = 0;

    if (n < 2)
        return respondError(client, "ERROR:NOT_AUTHORIZED");
    codeLen = buf[off++];
    if (off + codeLen > static_cast<size_t>(n))
        return respondError(client, "ERROR:NOT_AUTHORIZED");
    code.assign(reinterpret_cast<const char*>(buf + off), reinterpret_cast<const char*>(buf + off + codeLen));
    ipKey = cli.sin_addr.s_addr;
    auto itLobby = lobbies.find(code);
    if (itLobby != lobbies.end() && itLobby->second.creatorIp == ipKey && !itLobby->second.started)
        return performLobbyStart(client, code);
    respondError(client, "ERROR:NOT_AUTHORIZED");
}

void WindowsServer::handleUdpDatagram(char* buffer, int bytes, const sockaddr_in& remote)
{
    if (bytes >= 4 && static_cast<uint8_t>(buffer[0]) == 0x06) {
        if (!currentLobbyCode.empty()) {
            uint64_t epKey = (static_cast<uint64_t>(remote.sin_addr.s_addr) << 16) | ntohs(remote.sin_port);
            auto epIt = lobbyByEndpoint.find(epKey);
            if (epIt != lobbyByEndpoint.end() && epIt->second == currentLobbyCode)
                handleUdpInputPacket(remote, reinterpret_cast<uint8_t*>(buffer), static_cast<size_t>(bytes));
        }
        return;
    }
    buffer[bytes] = '\0';
    handleUdpTextMessage(remote, buffer, static_cast<size_t>(bytes));
}

void WindowsServer::handleUdpInputPacket(const sockaddr_in& remote, const uint8_t* data, size_t bytes)
{
    auto pkt = parseInputPacket(const_cast<uint8_t*>(data), bytes);
    uint32_t client_id = 0;

    if (!pkt)
        return;
    client_id = findClientId(remote);
    if (client_id == UINT32_MAX || !players.count(client_id)) {
        if (!ensureClientAndPlayer(remote, client_id))
            return;
    }
    noteClientActivity(client_id);
    pendingInputs.push_back(PlayerInputAction{client_id, *pkt});
}

void WindowsServer::handleUdpTextMessage(const sockaddr_in& remote, const char* data, size_t bytes)
{
    processMessage(remote, std::string(data, bytes));
}

bool WindowsServer::ensureClientAndPlayer(const sockaddr_in& remote, uint32_t& client_id)
{
    if (client_id == UINT32_MAX) {
        if (clients.size() >= MAX_CLIENTS)
            return false;
        client_id = static_cast<uint32_t>(clients.size());
        clients[client_id] = remote;
    } else
        clients[client_id] = remote;
    if (!players.count(client_id)) {
        ecs::components::Player p{};
        uint32_t ipKey = remote.sin_addr.s_addr;
        auto nit = pendingNamesByIp.find(ipKey);
        if (nit != pendingNamesByIp.end() && !nit->second.empty()) {
            p.name = nit->second.back();
            nit->second.pop_back();
            if (nit->second.empty()) pendingNamesByIp.erase(nit);
        }
        uint64_t epKey = (static_cast<uint64_t>(remote.sin_addr.s_addr) << 16) | ntohs(remote.sin_port);
        auto eit = lobbyByEndpoint.find(epKey);
        if (eit != lobbyByEndpoint.end())
            lobbyByClientId[client_id] = eit->second;
        players.emplace(client_id, p);
        std::cout << "[INFO] New player " << client_id << " (name='" << p.name << "') spawned at (" << p.posX << ", " << p.posY << ")" << std::endl;
    }
    return true;
}

void WindowsServer::startGameThreadIfNeeded()
{
    if (_gameThreadRunning.load())
        return;
    if (_gameThread.joinable()) {
        if (std::this_thread::get_id() != _gameThread.get_id())
            _gameThread.join();
    }
    _gameThreadRunning.store(true);
    udpEnabled = true;
    _gameThread = std::thread([this]() { this->gameThreadLoop(); });
}

void WindowsServer::gameThreadLoop()
{
    using namespace std::chrono_literals;

    while (_gameThreadRunning.load()) {
        handleIncomingDataImpl();
        updateGameLogic();
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    if (!_resumeLobbyCode.empty()) {
        startLobbyUdpThread(_resumeLobbyCode);
        std::cout << "[INFO][WIN] Returned to lobby state for code=" << _resumeLobbyCode << std::endl;
        _resumeLobbyCode.clear();
    }
}

void WindowsServer::onGameEnded(const std::string& code)
{
    _gameThreadRunning.store(false);
    udpEnabled = false;
    if (_gameThread.joinable() && std::this_thread::get_id() != _gameThread.get_id()) {
        _gameThread.join();
        startLobbyUdpThread(code);
        std::cout << "[INFO][WIN] Game ended for lobby=" << code << ", returning to lobby state." << std::endl;
    } else {
        _resumeLobbyCode = code;
    }
}
#endif // _WIN32
