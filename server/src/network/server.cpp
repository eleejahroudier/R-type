/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Wed, Sep, 2025                                                     *
 * Title           - Mirro_                                                        *
 * Description     -                                                                    *
 *     server                                                                           *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *       _|_|_|_|  _|_|_|    _|_|_|  _|_|_|_|_|  _|_|_|_|    _|_|_|  _|    _|           *
 *       _|        _|    _|    _|        _|      _|        _|        _|    _|           *
 *       _|_|_|    _|_|_|      _|        _|      _|_|_|    _|        _|_|_|_|           *
 *       _|        _|          _|        _|      _|        _|        _|    _|           *
 *       _|_|_|_|  _|        _|_|_|      _|      _|_|_|_|    _|_|_|  _|    _|           *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#include "server.hpp"
#include <atomic>
#include <csignal>
#include <iomanip>

template <typename T>
T clamp(T v, T lo, T hi) {
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

std::atomic<bool> g_running(true);

void signal_handler(int)
{
    g_running.store(false);
}

ServerBase::ServerBase()
{
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);
#ifdef _WIN32
    WSADATA wsaData;
    int wsaRes = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsaRes == 0) {
        wsaStarted = true;
    } else {
        std::cerr << "WSAStartup failed: " << wsaRes << std::endl;
    }
#endif
}

ServerBase::~ServerBase()
{}

bool ServerBase::initialize()
{
    if (!initUdp())
        return false;
    if (!initTcp())
        return false;
    enemySystem.setLevelChangeCallback([this]() {
        projectiles.clear();
    });
    return true;
}

void ServerBase::run() {
    using namespace std::chrono_literals;

    while (g_running.load()) {
        handleIncomingTcp();
        if (udpEnabled && !hasExternalGameLoop()) {
            handleIncomingData();
            updateGameLogic();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
}
void ServerBase::handleIncomingTcp()
{
    handleIncomingTcpImpl();
}

void ServerBase::cleanup() {
    cleanupSocketsImpl();
    clients.clear();
}

/**
 * @brief Serialize a Player component to a compact binary format.
 * @param player component to serialize.
 * @return Vector of bytes containing the serialized player.
 * @details
 *  Layout (little-endian):
 *   - [0] uint8  name_len
 *   - [1..n] char[name_len] name bytes
 *   - [..] uint32 entityId
 *   - [..] uint16 posX
 *   - [..] uint16 posY
 *   - [..] uint8  health
 *   - [..] uint8  shield
 *   - [..] uint8  level
 *   - [..] uint16 xp
 *   - [..] uint8  weapon
 *   - [..] uint8  alive (1/0)
 */
std::vector<uint8_t> ServerBase::serializePlayer(const ecs::components::Player& player)
{
    std::vector<uint8_t> data;

    uint8_t name_len = static_cast<uint8_t>(std::min(player.name.length(), size_t(255)));
    data.push_back(name_len);
    data.insert(data.end(), player.name.begin(), player.name.begin() + name_len);
    
    uint32_t entityId = player.entityId;
    data.push_back(entityId & 0xFF);
    data.push_back((entityId >> 8) & 0xFF);
    data.push_back((entityId >> 16) & 0xFF);
    data.push_back((entityId >> 24) & 0xFF);
    
    data.push_back(player.posX & 0xFF);
    data.push_back((player.posX >> 8) & 0xFF);
    data.push_back(player.posY & 0xFF);
    data.push_back((player.posY >> 8) & 0xFF);
    
    data.push_back(player.health);
    data.push_back(player.shield);
    data.push_back(player.level);
    
    data.push_back(player.xp & 0xFF);
    data.push_back((player.xp >> 8) & 0xFF);

    data.push_back(player.weapon);

    data.push_back(player.alive ? 1 : 0);
    
    data.push_back(player.isBlinking ? 1 : 0);
    
    // Convert blink timer from float to uint16 (milliseconds, clamped to 65535ms)
    uint16_t blinkTimerMs = static_cast<uint16_t>(std::min(player.blinkTimer * 1000.0f, 65535.0f));
    data.push_back(blinkTimerMs & 0xFF);
    data.push_back((blinkTimerMs >> 8) & 0xFF);

    return data;
}

std::vector<uint8_t> ServerBase::serializeGameStateBinary()
{
    std::vector<uint8_t> packet;
    
    packet.push_back(0x07);
    
    // Count only players from the currently running lobby
    uint32_t player_count = 0;
    for (const auto& [id, player] : players) {
        auto itLobby = lobbyByClientId.find(id);
        if (!currentLobbyCode.empty() && itLobby != lobbyByClientId.end() && itLobby->second == currentLobbyCode)
            ++player_count;
    }
    packet.push_back(player_count & 0xFF);
    packet.push_back((player_count >> 8) & 0xFF);
    packet.push_back((player_count >> 16) & 0xFF);
    packet.push_back((player_count >> 24) & 0xFF);
    
    for (const auto& [id, player] : players) {
        auto itLobby = lobbyByClientId.find(id);
        if (!currentLobbyCode.empty() && (itLobby == lobbyByClientId.end() || itLobby->second != currentLobbyCode))
            continue;
        packet.push_back(id & 0xFF);
        packet.push_back((id >> 8) & 0xFF);
        packet.push_back((id >> 16) & 0xFF);
        packet.push_back((id >> 24) & 0xFF);
        
        auto playerData = serializePlayer(player);
        packet.insert(packet.end(), playerData.begin(), playerData.end());        
    }

    uint32_t enemy_count = 0;
    for (const auto& [_, enemy] : enemies) {
        if (enemy.alive)
            ++enemy_count;
    }

    packet.push_back(enemy_count & 0xFF);
    packet.push_back((enemy_count >> 8) & 0xFF);
    packet.push_back((enemy_count >> 16) & 0xFF);
    packet.push_back((enemy_count >> 24) & 0xFF);

    for (const auto& [id, enemy] : enemies) {
        if (!enemy.alive)
            continue;

        packet.push_back(id & 0xFF);
        packet.push_back((id >> 8) & 0xFF);
        packet.push_back((id >> 16) & 0xFF);
        packet.push_back((id >> 24) & 0xFF);

        packet.push_back(enemy.type);

        packet.push_back(enemy.posX & 0xFF);
        packet.push_back((enemy.posX >> 8) & 0xFF);
        packet.push_back(enemy.posY & 0xFF);
        packet.push_back((enemy.posY >> 8) & 0xFF);

        packet.push_back(enemy.health);
        packet.push_back(enemy.state);
        packet.push_back(enemy.alive ? 1 : 0);
    }

    serializeProjectilesBinary(packet);
    std::cout << "[DEBUG] State counts => players=" << players.size() << " enemies=" << enemy_count << " projectiles active=";
    size_t act = 0; for (auto &p : projectiles) if (p.active) ++act; std::cout << act << std::endl;
    return packet;
}


/**
 * @brief Append active projectiles to the game state packet.
 * @param packet Packet buffer to append to.
 * @details
 *  Projectile section:
 *   - uint32 projectile_count
 *   - For each active projectile:
 *       - uint8  owner
 *       - uint8  type
 *       - uint16 posX (clamped to [0, 65535])
 *       - uint16 posY (clamped to [0, 65535])
 *       - int16  velX  (clamped to [-32768, 32767])
 *       - int16  velY  (clamped to [-32768, 32767])
 *       - uint16 remainingLifeMs (clamped to [0, 65535])
 */
 
void ServerBase::serializeProjectilesBinary(std::vector<uint8_t>& packet)
{
    uint32_t projectile_count = 0;

    for (auto &p : projectiles) {
        if (p.active)
            projectile_count++;
    }
    packet.push_back(projectile_count & 0xFF);
    packet.push_back((projectile_count >> 8) & 0xFF);
    packet.push_back((projectile_count >> 16) & 0xFF);
    packet.push_back((projectile_count >> 24) & 0xFF);

    for (auto &pr : projectiles) {
        if (!pr.active)
            continue;
        auto itLobbyShooter = lobbyByClientId.find(pr.shooterId);
        if (!currentLobbyCode.empty() && itLobbyShooter != lobbyByClientId.end() && itLobbyShooter->second != currentLobbyCode)
            continue;
        uint16_t px = static_cast<uint16_t>(clamp(pr.posX, 0.f, 65535.f));
        uint16_t py = static_cast<uint16_t>(clamp(pr.posY, 0.f, 65535.f));
        int16_t vx = static_cast<int16_t>(clamp(pr.velX, -32768.f, 32767.f));
        int16_t vy = static_cast<int16_t>(clamp(pr.velY, -32768.f, 32767.f));
        uint16_t lifeMs = static_cast<uint16_t>(clamp((pr.maxLifetime - pr.lifetime) * 1000.f, 0.f, 65535.f));

        packet.push_back(pr.owner);
        packet.push_back(pr.type);
        uint32_t sid = pr.shooterId;
        packet.push_back(sid & 0xFF);
        packet.push_back((sid >> 8) & 0xFF);
        packet.push_back((sid >> 16) & 0xFF);
        packet.push_back((sid >> 24) & 0xFF);
        packet.push_back(px & 0xFF);
        packet.push_back((px >> 8) & 0xFF);
        packet.push_back(py & 0xFF);
        packet.push_back((py >> 8) & 0xFF);
        packet.push_back(vx & 0xFF);
        packet.push_back((vx >> 8) & 0xFF);
        packet.push_back(vy & 0xFF);
        packet.push_back((vy >> 8) & 0xFF);
        packet.push_back(lifeMs & 0xFF);
        packet.push_back((lifeMs >> 8) & 0xFF);
    }
}

void ServerBase::sendBinaryGameState() {
    auto binaryData = serializeGameStateBinary();
    static auto last = std::chrono::steady_clock::now();
    auto now = std::chrono::steady_clock::now();

    if (now - last > std::chrono::seconds(1)) {
        size_t activeProjectiles = 0; for (auto &p : projectiles) if (p.active) ++activeProjectiles;
        std::cout << "[DEBUG] sendBinaryGameState: size=" << binaryData.size() << " players=" << players.size()
                  << " enemies_alive="; size_t ea=0; for (auto &e: enemies) if (e.second.alive) ++ea; std::cout << ea
                  << " projectiles_active=" << activeProjectiles << std::endl;
        last = now;
    }
    if (!udpEnabled || currentLobbyCode.empty())
        return;
    for (const auto& c : clients) {
        auto itClientLobby = lobbyByClientId.find(c.first);
        if (itClientLobby == lobbyByClientId.end() || itClientLobby->second != currentLobbyCode)
            continue;
        char ipbuf[INET_ADDRSTRLEN]{};
        inet_ntop(AF_INET, &c.second.sin_addr, ipbuf, sizeof(ipbuf));
        std::cout << "[DEBUG] Sending to client (lobby=" << currentLobbyCode << "): " << ipbuf << ":" << ntohs(c.second.sin_port) << std::endl;
        std::string payload(reinterpret_cast<const char*>(binaryData.data()), binaryData.size());
        sendToClient(c.second, payload);
    }
}
