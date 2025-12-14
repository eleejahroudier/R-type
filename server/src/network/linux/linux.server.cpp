#ifndef _WIN32
#include "linux.server.hpp"
#include <cstring>
#include <iostream>
#include <random>
#include <tuple>
#include <array>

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

using namespace network;

bool LinuxServer::setNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags < 0)
        return false;
    return (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == 0);
}

bool LinuxServer::createUdpSocket()
{
    socket = ::socket(AF_INET, SOCK_DGRAM, 0);
    if (socket < 0) {
        std::perror("socket");
        return false;
    }
    return true;
}

bool LinuxServer::configureUdpSocket()
{
    int opt = 1;

    if (setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::perror("setsockopt SO_REUSEADDR");
        return false;
    }
    return true;
}

bool LinuxServer::bindUdpSocket()
{
    _udpBindAddr = {};
    _udpBindAddr.sin_family = AF_INET;
    _udpBindAddr.sin_port = htons(PORT);
    _udpBindAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(socket, reinterpret_cast<const sockaddr*>(&_udpBindAddr), sizeof(_udpBindAddr)) < 0) {
        std::perror("bind");
        return false;
    }
    if (!setNonBlocking(socket)) {
        std::perror("fcntl O_NONBLOCK");
        return false;
    }
    return true;
}

bool LinuxServer::initUdp()
{
    if (!createUdpSocket())
        return false;
    if (!configureUdpSocket())
        return false;
    if (!bindUdpSocket())
        return false;
    return true;
}

bool LinuxServer::createTcpSocket()
{
    tcpSocket = ::socket(AF_INET, SOCK_STREAM, 0);
    if (tcpSocket < 0) {
        std::perror("socket TCP");
        return false;
    }
    return true;
}

bool LinuxServer::configureTcpSocket()
{
    int opt = 1;

    if (setsockopt(tcpSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::perror("setsockopt TCP SO_REUSEADDR");
        return false;
    }
    return true;
}

bool LinuxServer::bindAndListenTcpSocket(int backlog)
{
    _tcpBindAddr = {};
    _tcpBindAddr.sin_family = AF_INET;
    _tcpBindAddr.sin_port = htons(TCP_PORT);
    _tcpBindAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (::bind(tcpSocket, reinterpret_cast<const sockaddr*>(&_tcpBindAddr), sizeof(_tcpBindAddr)) < 0) {
        std::perror("bind TCP");
        return false;
    }
    if (::listen(tcpSocket, backlog) < 0) {
        std::perror("listen TCP");
        return false;
    }
    if (!setNonBlocking(tcpSocket)) {
        std::perror("fcntl TCP O_NONBLOCK");
        return false;
    }
    return true;
}

bool LinuxServer::initTcp()
{
    if (!createTcpSocket())
        return false;
    if (!configureTcpSocket())
        return false;
    if (!bindAndListenTcpSocket(8))
        return false;
    return true;
}

void LinuxServer::handleIncomingTcpImpl()
{
    for (;;) {
        if (!acceptPendingTcpConnections())
            break;
    }
}

bool LinuxServer::acceptPendingTcpConnections()
{

    sockaddr_in cli{};
    socklen_t l = sizeof(cli);
    int cfd = ::accept(tcpSocket, reinterpret_cast<sockaddr*>(&cli), &l);

    if (cfd < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return false;
        std::perror("accept TCP");
        return false;
    }
    processTcpClient(cfd, cli);
    return true;
}

void LinuxServer::processTcpClient(int cfd, const sockaddr_in& cli)
{
    setNonBlocking(cfd);
    uint8_t buf[512];
    ssize_t n = ::recv(cfd, buf, sizeof(buf), 0);

    if (n <= 0) {
        ::close(cfd);
        return;
    }
    switch (buf[0]) {
        case 0x01:
            handleTcpName(cfd, cli, buf, n);
            break;
        case 0x02:
            handleTcpCreate(cfd, cli, buf, n);
            break;
        case 0x03:
            handleTcpJoin(cfd, cli, buf, n);
            break;
        case 0x04:
            handleTcpStart(cfd, cli, buf, n);
            break;
        default:
            break;
    }
    ::close(cfd);
}

int LinuxServer::createPerLobbyUdpSocket(uint16_t &outPort)
{
    int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
    int opt = 1;
    sockaddr_in addr{}; 

    if (fd < 0) {
        std::perror("socket per-lobby");
        return -1;
    }
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::perror("setsockopt per-lobby");
        ::close(fd);
        return -1;
    }
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(0);
    if (::bind(fd, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind per-lobby");
        ::close(fd);
        return -1;
    }
    socklen_t alen = sizeof(addr);
    if (::getsockname(fd, reinterpret_cast<sockaddr*>(&addr), &alen) == 0)
        outPort = ntohs(addr.sin_port);
    else {
        std::perror("getsockname per-lobby");
        ::close(fd);
        return -1;
    }
    setNonBlocking(fd);
    return fd;
}

void LinuxServer::startLobbyUdpThread(const std::string& code)
{
    auto it = lobbies.find(code);
    if (it == lobbies.end())
        return;
    auto &lm = it->second;
    if (lm.udpFd < 0)
        return;
    lm.udpThreadRunning.store(true);
    lm.udpThread = std::thread([this, code, fd = lm.udpFd]() mutable {
        lobbyUdpLoop(code, fd);
    });
}

void LinuxServer::stopLobbyUdpThread(const std::string& code)
{
    auto it = lobbies.find(code);
    if (it == lobbies.end())
        return;
    auto &lm = it->second;
    if (lm.udpThreadRunning.load()) {
        lm.udpThreadRunning.store(false);
        if (lm.udpThread.joinable()) lm.udpThread.join();
    }
}

void LinuxServer::lobbyUdpLoop(const std::string& code, int fd)
{
    std::array<char, BUFFER_SIZE> buf{};
    sockaddr_in remote_ep{};
    socklen_t addrlen = sizeof(remote_ep);
    ssize_t bytes = 0;
    auto lastCheck = std::chrono::steady_clock::now();

    while (lobbies[code].udpThreadRunning.load()) {
        addrlen = sizeof(remote_ep);
        bytes = ::recvfrom(fd, buf.data(), BUFFER_SIZE - 1, 0, reinterpret_cast<sockaddr*>(&remote_ep), &addrlen);
        if (bytes < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                // Periodically check for inactive clients even while idling in lobby
                auto now = std::chrono::steady_clock::now();
                if (now - lastCheck > std::chrono::milliseconds(500)) {
                    checkClientTimeouts();
                    lastCheck = now;
                }
                continue;
            }
            std::perror("recvfrom per-lobby");
            break;
        }
        if (bytes == 0) continue;
        handleUdpDatagram(buf.data(), bytes, remote_ep);
        // Update inactivity scan after processing a packet
        auto now = std::chrono::steady_clock::now();
        if (now - lastCheck > std::chrono::milliseconds(500)) {
            checkClientTimeouts();
            lastCheck = now;
        }
    }
}

void LinuxServer::handleTcpName(int, const sockaddr_in& cli, const uint8_t* buf, ssize_t n)
{
    uint8_t nameLen = 0;
    std::string name;
    uint32_t ipKey = 0;

    if (n < 2)
        return;
    nameLen = buf[1];
    if (2 + nameLen > n)
        return;
    name.assign(reinterpret_cast<const char*>(buf + 2), reinterpret_cast<const char*>(buf + 2 + nameLen));
    ipKey = cli.sin_addr.s_addr;
    pendingNamesByIp[ipKey].push_back(name);
    std::cout << "[TCP] Registered name for IP " << inet_ntoa(cli.sin_addr) << ": " << name << std::endl;
}

void LinuxServer::handleTcpCreate(int cfd, const sockaddr_in& cli, const uint8_t* buf, ssize_t n)
{
    uint8_t nameLen = 0;
    std::string name;
    uint32_t ipKey = 0;
    std::string code;
    uint16_t udpPort = 0;
    int lfd = -1;

    if (n < 2)
        return;
    nameLen = buf[1];
    if (2 + nameLen > n)
        return;
    name.assign(reinterpret_cast<const char*>(buf + 2), reinterpret_cast<const char*>(buf + 2 + nameLen));
    ipKey = cli.sin_addr.s_addr;
    do {
        code = gen_lobby_code();
    } while (lobbies.find(code) != lobbies.end());
    lfd = createPerLobbyUdpSocket(udpPort);
    setupLobbyMeta(code, ipKey, lfd, udpPort);
    startLobbyUdpThread(code);
    lobbyByIp[ipKey] = code;
    respondJoinOk(cfd, cli, code, udpPort, false);
}

void LinuxServer::handleTcpJoin(int cfd, const sockaddr_in& cli, const uint8_t* buf, ssize_t n)
{
    std::string code;
    std::string name;
    uint32_t ipKey = 0;
    auto it = lobbies.end();

    if (!parseJoinPayload(buf, n, code, name))
        return;
    ipKey = cli.sin_addr.s_addr;
    it = lobbies.find(code);
    if (it != lobbies.end()) {
        lobbyByIp[ipKey] = code;
    respondJoinOk(cfd, cli, code, it->second.udpPort, true);
    } else
        respondError(cfd, "ERROR:INVALID_CODE");
}

void LinuxServer::handleTcpStart(int cfd, const sockaddr_in& cli, const uint8_t* buf, ssize_t n)
{
    size_t off = 1;
    uint8_t codeLen = 0;
    std::string code;
    uint32_t ipKey = 0;
    auto itLobby = lobbies.end();

    if (n < 2)
        return respondError(cfd, "ERROR:NOT_AUTHORIZED");
    codeLen = buf[off++];
    if (off + codeLen > static_cast<size_t>(n))
        return respondError(cfd, "ERROR:NOT_AUTHORIZED");
    code.assign(reinterpret_cast<const char*>(buf + off), reinterpret_cast<const char*>(buf + off + codeLen));
    ipKey = cli.sin_addr.s_addr;
    itLobby = lobbies.find(code);
    if (itLobby != lobbies.end() && itLobby->second.creatorIp == ipKey && !itLobby->second.started)
        return performLobbyStart(cfd, code);
    respondError(cfd, "ERROR:NOT_AUTHORIZED");
}

bool LinuxServer::parseJoinPayload(const uint8_t* buf, ssize_t n, std::string& outCode, std::string& outName)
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

void LinuxServer::setupLobbyMeta(const std::string& code, uint32_t ipKey, int udpFd, uint16_t udpPort)
{
    auto &lm = lobbies[code];

    lm.creatorIp = ipKey;
    lm.started = false;
    lm.udpFd = udpFd;
    lm.udpPort = udpPort;
}

void LinuxServer::respondJoinOk(int cfd, const sockaddr_in& cli, const std::string& code, uint16_t udpPort, bool isJoin)
{
    std::string reply = isJoin
        ? (std::string("LOBBY_JOINED:") + std::to_string(udpPort))
        : (std::string("LOBBY_CREATED:") + code + ":" + std::to_string(udpPort));

    ::send(cfd, reply.c_str(), reply.size(), 0);
    if (isJoin)
        std::cout << "[TCP] Client " << inet_ntoa(cli.sin_addr) << " joined lobby code=" << code << " udp_port=" << udpPort << std::endl;
    else
        std::cout << "[TCP] Lobby created code=" << code << " udp_port=" << udpPort << " by " << inet_ntoa(cli.sin_addr) << std::endl;
}

void LinuxServer::respondError(int cfd, const char* msg)
{
    ::send(cfd, msg, std::strlen(msg), 0);
}

void LinuxServer::performLobbyStart(int cfd, const std::string& code)
{
    auto itLobby = lobbies.find(code);
    auto &lm = itLobby->second;

    if (itLobby == lobbies.end())
        return respondError(cfd, "ERROR:NOT_AUTHORIZED");
    lm.started = true;
    currentLobbyCode = code;
    stopLobbyUdpThread(code);
    if (_gameThread.joinable()) {
        if (std::this_thread::get_id() != _gameThread.get_id())
            _gameThread.join();
    }
    if (_gameThreadRunning.load()) {
        _gameThreadRunning.store(false);
        if (_gameThread.joinable()) _gameThread.join();
    }
    if (socket >= 0 && socket != lm.udpFd)
        ::close(socket);
    socket = lm.udpFd;
    _udpBindAddr = {};
    _udpBindAddr.sin_family = AF_INET;
    _udpBindAddr.sin_port = htons(lm.udpPort);
    _udpBindAddr.sin_addr.s_addr = htonl(INADDR_ANY);
    udpEnabled = true;
    currentGameStart = std::chrono::steady_clock::now();
    ::send(cfd, "GAME_STARTED", std::strlen("GAME_STARTED"), 0);
    startGameThreadIfNeeded();
    std::cout << "[TCP] Lobby started by creator code=" << currentLobbyCode << std::endl;
}

void LinuxServer::handleIncomingDataImpl()
{
    for (;;) {
        sockaddr_in remote_ep{};
        socklen_t addrlen = sizeof(remote_ep);
        ssize_t bytes = ::recvfrom(socket, _udpBuffer.data(), BUFFER_SIZE - 1, 0, reinterpret_cast<sockaddr*>(&remote_ep), &addrlen);

        if (bytes < 0) {
            if (errno == EWOULDBLOCK || errno == EAGAIN) break;
            std::perror("recvfrom");
            break;
        }
        if (bytes == 0)
            continue;
        handleUdpDatagram(_udpBuffer.data(), bytes, remote_ep);
    }
}

void LinuxServer::handleUdpDatagram(char* buffer, ssize_t bytes, const sockaddr_in& remote)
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
void LinuxServer::handleUdpInputPacket(const sockaddr_in& remote, const uint8_t* data, size_t bytes)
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
    // Note activity and queue input
    noteClientActivity(client_id);
    pendingInputs.push_back(PlayerInputAction{client_id, *pkt});
}

void LinuxServer::handleUdpTextMessage(const sockaddr_in& remote, const char* data, size_t bytes)
{
    processMessage(remote, std::string(data, bytes));
}

bool LinuxServer::ensureClientAndPlayer(const sockaddr_in& remote, uint32_t& client_id)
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

void LinuxServer::sendToClientImpl(const sockaddr_in& remote_ep, const std::string& msg)
{
    ::sendto(socket, msg.data(), msg.size(), 0, reinterpret_cast<const sockaddr*>(&remote_ep), sizeof(remote_ep));
}

void LinuxServer::cleanupSocketsImpl()
{
    _gameThreadRunning.store(false);
    if (_gameThread.joinable())
        _gameThread.join();
    for (auto &kv : lobbies) {
        auto &lm = kv.second;
        lm.udpThreadRunning.store(false);
        if (lm.udpThread.joinable())
            lm.udpThread.join();
        if (lm.udpFd >= 0 && lm.udpFd != socket) {
            ::close(lm.udpFd);
            lm.udpFd = -1;
        }
    }
    if (socket >= 0) {
        ::close(socket);
        socket = -1;
    }
    if (tcpSocket >= 0) {
        ::close(tcpSocket);
        tcpSocket = -1;
    }
}

void LinuxServer::startGameThreadIfNeeded()
{
    if (_gameThreadRunning.load())
        return;
    if (_gameThread.joinable()) {
        if (std::this_thread::get_id() != _gameThread.get_id())
            _gameThread.join();
    }
    _gameThreadRunning.store(true);
    udpEnabled = true;
    _gameThread = std::thread([this]() {
        this->gameThreadLoop();
    });
}

void LinuxServer::gameThreadLoop()
{
    using namespace std::chrono_literals;

    while (_gameThreadRunning.load()) {
        handleIncomingDataImpl();
        updateGameLogic();
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    if (!_resumeLobbyCode.empty()) {
        startLobbyUdpThread(_resumeLobbyCode);
        std::cout << "[INFO] Returned to lobby state for code=" << _resumeLobbyCode << std::endl;
        _resumeLobbyCode.clear();
    }
}

void LinuxServer::onGameEnded(const std::string& code)
{
    _gameThreadRunning.store(false);
    udpEnabled = false;
    if (_gameThread.joinable() && std::this_thread::get_id() != _gameThread.get_id()) {
        _gameThread.join();
        startLobbyUdpThread(code);
        std::cout << "[INFO] Game ended for lobby=" << code << ", returning to lobby state." << std::endl;
    } else
        _resumeLobbyCode = code;
}

#endif // !_WIN32
