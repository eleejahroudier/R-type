/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Wed, Sep, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     server_game                                                                      *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ *
 *                                                                                      *
 *       ▄▀▀█▄▄▄▄  ▄▀▀▄▀▀▀▄  ▄▀▀█▀▄    ▄▀▀▀█▀▀▄  ▄▀▀█▄▄▄▄  ▄▀▄▄▄▄   ▄▀▀▄ ▄▄             *
 *      ▐  ▄▀   ▐ █   █   █ █   █  █  █    █  ▐ ▐  ▄▀   ▐ █ █    ▌ █  █   ▄▀            *
 *        █▄▄▄▄▄  ▐  █▀▀▀▀  ▐   █  ▐  ▐   █       █▄▄▄▄▄  ▐ █      ▐  █▄▄▄█             *
 *        █    ▌     █          █        █        █    ▌    █         █   █             *
 *       ▄▀▄▄▄▄    ▄▀        ▄▀▀▀▀▀▄   ▄▀        ▄▀▄▄▄▄    ▄▀▄▄▄▄▀   ▄▀  ▄▀             *
 *       █    ▐   █         █       █ █          █    ▐   █     ▐   █   █               *
 *       ▐        ▐         ▐       ▐ ▐          ▐        ▐         ▐   ▐               *
 *                                                                                      *
 * ------------------------------------------------------------------------------------ */

#include "server.hpp"
#include "../../ecs/system/blink.system.hpp"

void ServerBase::integrateInputs(float dt)
{
    std::unordered_map<uint32_t,uint8_t> merged;

    for (auto &a : pendingInputs)
        merged[a.playerId] = a.packet.flags;

    for (auto &kv : merged) {
        auto it = players.find(kv.first);
        if (it == players.end()) {
            ecs::components::Player p{};
            p.posX = 50 + (kv.first * 100);
            p.posY = 100 + (kv.first * 100);
            players.emplace(kv.first, p);
            it = players.find(kv.first);
            std::cout << "[INFO] Player " << kv.first << " created at (" << p.posX << ", " << p.posY << ")" << std::endl;
        }
        ecs::systems::weapon::applyWeaponInput(lastInputFlags, kv, it->second);
        applyInputToPlayer(it->second, kv.second, basePlayerSpeed, dt);
        
        std::cout << "P" << kv.first << " pos=" << it->second.posX << "," << it->second.posY 
                  << " xp=" << it->second.xp << std::endl;
        
        ecs::systems::projectile::applyPlayerProjectileInputs(projectiles, it->second, kv.first, kv.second, dt);
    }
    pendingInputs.clear();
}

void ServerBase::cleanupDeadEntities() {
    for (auto it = enemies.begin(); it != enemies.end();) {
        if (!it->second.alive) {
            std::cout << "[CLEANUP] Enemy " << it->first << " removed" << std::endl;
            it = enemies.erase(it);
        } else {
            ++it;
        }
    }
    
    size_t projectilesBefore = projectiles.size();
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
            [](const auto& p) { return !p.active; }),
        projectiles.end()
    );
    size_t projectilesRemoved = projectilesBefore - projectiles.size();
    
    if (projectilesRemoved > 0) {
        std::cout << "[CLEANUP] Removed " << projectilesRemoved << " inactive projectiles (total now: " 
                  << projectiles.size() << ")" << std::endl;
    }
    
    if (projectiles.size() > 100) {
        std::cerr << "[WARNING] Too many projectiles (" << projectiles.size() << "), forcing cleanup!" << std::endl;
        if (projectiles.size() > 50) {
            projectiles.erase(projectiles.begin(), projectiles.begin() + (projectiles.size() - 50));
        }
    }
}

void ServerBase::updateGameLogic() {
    if (currentLobbyCode.empty())
        return;
    
    checkClientTimeouts();
    
    static auto last = std::chrono::steady_clock::now();
    static auto lastCleanup = std::chrono::steady_clock::now();
    static double acc = 0.0;
    static double stateUpdateAcc = 0.0;
    
    const double tick = 1.0/60.0;
    const double stateUpdateInterval = 1.0/30.0;
    
    auto now = std::chrono::steady_clock::now();
    double frame = std::chrono::duration<double>(now - last).count();

    last = now;
    if (frame > 0.25)
        frame = 0.25;
    
    acc += frame;
    stateUpdateAcc += frame;
    
    int ticksProcessed = 0;
    const int MAX_TICKS_PER_FRAME = 5;
    
    while (acc >= tick && ticksProcessed < MAX_TICKS_PER_FRAME) {
        uint8_t maxPlayerLevel = 1;

        integrateInputs(static_cast<float>(tick));
        ecs::systems::updatePlayerBlink(players, static_cast<float>(tick));
        
        for (const auto &kv : players) {
            if (kv.second.level > maxPlayerLevel) {
                maxPlayerLevel = kv.second.level;
            }
        }
        
        if (enemySystem.getDifficultyLevel() != maxPlayerLevel)
            enemySystem.setDifficultyLevel(maxPlayerLevel);
        
        if (!players.empty())
            enemySystem.update(static_cast<float>(tick), enemies);
        
        ecs::systems::projectile::updateProjectiles(projectiles, static_cast<float>(tick));
        ecs::systems::projectile::enemyAutoFire(projectiles, enemies, players, static_cast<float>(tick));
        ecs::systems::projectile::checkProjectileEnemyCollisions(projectiles, enemies, players);
        ecs::systems::projectile::checkEnemyProjectilePlayerCollisions(projectiles, players);
        
        if (!players.empty() && !enemies.empty())
            checkPlayerEnemyCollisions(players, enemies);
        
        if (verifyGameEnded()) {
            acc = 0.0;
            break;
        }
        
        acc -= tick;
        ticksProcessed++;
    }
    
    if (ticksProcessed >= MAX_TICKS_PER_FRAME) {
        std::cerr << "[WARNING] Frame took too long, skipping " << (acc / tick) << " ticks" << std::endl;
        acc = 0.0;
    }
    
    if (stateUpdateAcc >= stateUpdateInterval) {
        sendBinaryGameState();
        stateUpdateAcc = 0.0;
    }
    
    if (now - lastCleanup > std::chrono::seconds(1)) {
        cleanupDeadEntities();
        lastCleanup = now;
    }
}

void ServerBase::processMessage(const sockaddr_in& client_addr, const std::string& message)
{
    char ipbuf[INET_ADDRSTRLEN]{};
    inet_ntop(AF_INET, &client_addr.sin_addr, ipbuf, sizeof(ipbuf));
    
    // std::cout << "[RECV] From " << ipbuf << ":" << ntohs(client_addr.sin_port) << " : " << message << std::endl;

    if (message.rfind("LOBBY:", 0) == 0 || message.rfind("HELLO:", 0) == 0) {
        size_t sep = message.find(':');
        std::string code = (sep != std::string::npos) ? message.substr(sep + 1) : std::string();
        if (!code.empty()) {
            auto itLobby = lobbies.find(code);
            if (itLobby != lobbies.end()) {
                uint64_t epKey = (static_cast<uint64_t>(client_addr.sin_addr.s_addr) << 16) | ntohs(client_addr.sin_port);
                lobbyByEndpoint[epKey] = code;
                uint32_t cid = findClientId(client_addr);
                if (cid == UINT32_MAX) {
                    if (clients.size() < MAX_CLIENTS) {
                        cid = static_cast<uint32_t>(clients.size());
                        clients[cid] = client_addr;
                        std::cout << "[INFO] Client " << cid << " registered via LOBBY/HELLO" << std::endl;
                    } else {
                        std::cout << "[INFO] Connection rejected (LOBBY/HELLO) - server full" << std::endl;
                        sendToClient(client_addr, "ERROR:FULL");
                        return;
                    }
                }
                lobbyByClientId[cid] = code;
                noteClientActivity(cid);
                return;
            }
        }
    }

    uint32_t client_id = findClientId(client_addr);
    if (client_id == UINT32_MAX) {
        if (clients.size() >= MAX_CLIENTS) {
            std::cout << "[INFO] Connection rejected - server full" << std::endl;
            sendToClient(client_addr, "ERROR:FULL");
            return;
        }
        client_id = static_cast<uint32_t>(clients.size());
        clients[client_id] = client_addr;
        std::cout << "[INFO] Client " << client_id << " connected" << std::endl;
        sendToClient(client_addr, "WELCOME:" + std::to_string(client_id));
    }
    
    noteClientActivity(client_id);
    
    std::string m = message;
    auto l = m.find_first_not_of(" \t\r\n");
    if (l == std::string::npos) return;
    auto r = m.find_last_not_of(" \t\r\n");
    m = m.substr(l, r - l + 1);

    if (m == "PING")
        sendToClient(client_addr, "PONG");
    else
        broadcastToOthers(client_addr, "MSG:" + std::to_string(client_id) + ":" + m);
}