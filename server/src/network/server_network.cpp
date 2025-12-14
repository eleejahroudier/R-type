/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Wed, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     server_network                                                                   *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *             ███████╗██████╗ ██╗████████╗███████╗ ██████╗██╗  ██╗                     *
 *             ██╔════╝██╔══██╗██║╚══██╔══╝██╔════╝██╔════╝██║  ██║                     *
 *             █████╗  ██████╔╝██║   ██║   █████╗  ██║     ███████║                     *
 *             ██╔══╝  ██╔═══╝ ██║   ██║   ██╔══╝  ██║     ██╔══██║                     *
 *             ███████╗██║     ██║   ██║   ███████╗╚██████╗██║  ██║                     *
 *             ╚══════╝╚═╝     ╚═╝   ╚═╝   ╚══════╝ ╚═════╝╚═╝  ╚═╝                     *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#include "server.hpp"

void ServerBase::handleIncomingData()
{
    handleIncomingDataImpl();
}

void ServerBase::sendToClient(const sockaddr_in& remote_ep, const std::string& msg)
{
    sendToClientImpl(remote_ep, msg);
}

void ServerBase::broadcastToOthers(const sockaddr_in& sender_addr, const std::string& msg)
{
    for (const auto& c : clients) {
        const auto& a = c.second;
        if (a.sin_addr.s_addr == sender_addr.sin_addr.s_addr && a.sin_port == sender_addr.sin_port)
            continue;
        sendToClient(a, msg);
    }
}

void ServerBase::broadcastToAll(const std::string& msg)
{
    for (const auto& c : clients)
        sendToClient(c.second, msg);
}

void ServerBase::broadcastToLobby(const std::string& lobbyCode, const std::string& msg)
{
    if (lobbyCode.empty())
        return;
    for (const auto& c : clients) {
        auto itLobby = lobbyByClientId.find(c.first);
        if (itLobby == lobbyByClientId.end())
            continue;
        if (itLobby->second != lobbyCode)
            continue;
        sendToClient(c.second, msg);
    }
}

std::string ServerBase::getClientKey(const sockaddr_in& client_addr) const
{
    char ipbuf[INET_ADDRSTRLEN]{};

    inet_ntop(AF_INET, &client_addr.sin_addr, ipbuf, sizeof(ipbuf));
    return std::string(ipbuf) + ":" + std::to_string(ntohs(client_addr.sin_port));
}

uint32_t ServerBase::findClientId(const sockaddr_in& client_addr) const
{
    for (const auto& c : clients) {
        const auto& a = c.second;
        if (a.sin_addr.s_addr == client_addr.sin_addr.s_addr && a.sin_port == client_addr.sin_port)
            return c.first;
    }
    return UINT32_MAX;
}

void ServerBase::endCurrentGame(const std::string &reason)
{
    const std::string code = currentLobbyCode;

    if (currentLobbyCode.empty())
        return;
    broadcastToLobby(code, std::string("GAME_OVER:") + reason);
    enemies.clear();
    projectiles.clear();
    pendingInputs.clear();
    lastInputFlags.clear();
    for (auto &kv : players) {
        auto &p = kv.second;
        p.health = 100;
        p.shield = 0;
        p.posX = 0;
        p.posY = 0;
        p.alive = true;
        p.isBlinking = false;
        p.blinkTimer = 0.f;
    }
    auto itLobby = lobbies.find(code);
    if (itLobby != lobbies.end())
        itLobby->second.started = false;
    currentLobbyCode.clear();
    onGameEnded(code);
}

bool ServerBase::verifyGameEnded()
{
    std::size_t totalInLobby = 0;
    std::size_t aliveInLobby = 0;

    if (!currentLobbyCode.empty()) {
        totalInLobby = 0;
        aliveInLobby = 0;
        for (const auto &kv : players) {
            auto itLobby = lobbyByClientId.find(kv.first);
            if (itLobby == lobbyByClientId.end() || itLobby->second != currentLobbyCode)
                continue;
            totalInLobby++;
            if (kv.second.alive)
                aliveInLobby++;
        }
        const auto now = std::chrono::steady_clock::now();
        size_t activeClients = countActiveClientsInLobby(currentLobbyCode);
        if (activeClients == 0) {
            auto dt = std::chrono::duration_cast<std::chrono::seconds>(now - currentGameStart).count();
            if (dt >= NO_PLAYER_GRACE_SEC) {
                endCurrentGame("NO_PLAYERS");
                return true;
            }
        }
        if (totalInLobby > 0 && aliveInLobby == 0) {
            endCurrentGame("ALL_DEAD");
            return true;
        }
    }
    return false;
}

size_t ServerBase::countActiveClientsInLobby(const std::string& code)
{
    if (code.empty()) return 0;
    const auto now = std::chrono::steady_clock::now();
    size_t count = 0;
    std::lock_guard<std::mutex> lock(netMutex);
    for (const auto &kv : clients) {
        uint32_t cid = kv.first;
        auto itLobby = lobbyByClientId.find(cid);
        if (itLobby == lobbyByClientId.end() || itLobby->second != code)
            continue;
        auto itLast = clientLastSeen.find(cid);
        if (itLast == clientLastSeen.end())
            continue;
        auto dt = std::chrono::duration_cast<std::chrono::seconds>(now - itLast->second).count();
        if (dt < CLIENT_TIMEOUT_SEC)
            ++count;
    }
    return count;
}

void ServerBase::noteClientActivity(uint32_t clientId)
{
    if (clientId == UINT32_MAX)
        return;
    std::lock_guard<std::mutex> lock(netMutex);
    clientLastSeen[clientId] = std::chrono::steady_clock::now();
}

void ServerBase::removeClient(uint32_t clientId)
{
    std::lock_guard<std::mutex> lock(netMutex);
    auto it = clients.find(clientId);
    if (it == clients.end())
        return;
    const auto &addr = it->second;
    uint64_t epKey = (static_cast<uint64_t>(addr.sin_addr.s_addr) << 16) | ntohs(addr.sin_port);
    auto epIt = lobbyByEndpoint.find(epKey);
    if (epIt != lobbyByEndpoint.end())
        lobbyByEndpoint.erase(epIt);
    lobbyByClientId.erase(clientId);
    players.erase(clientId);
    lastInputFlags.erase(clientId);
    clients.erase(it);
    clientLastSeen.erase(clientId);
    std::cout << "[TIMEOUT] Disconnected client id=" << clientId << std::endl;
}

void ServerBase::checkClientTimeouts()
{
    const auto now = std::chrono::steady_clock::now();
    std::vector<uint32_t> toDrop;
    {
        std::lock_guard<std::mutex> lock(netMutex);
        for (const auto &kv : clients) {
            uint32_t cid = kv.first;
            auto itLast = clientLastSeen.find(cid);
            if (itLast == clientLastSeen.end())
                continue;
            auto dt = std::chrono::duration_cast<std::chrono::seconds>(now - itLast->second).count();
            if (dt >= CLIENT_TIMEOUT_SEC)
                toDrop.push_back(cid);
        }
    }
    for (auto cid : toDrop)
        removeClient(cid);
}
