/* ------------------------------------------------------------------------------------ *
 *                                                                                      *
 * EPITECH PROJECT - Thu, Oct, 2025                                                     *
 * Title           - Mirro_Rtype                                                        *
 * Description     -                                                                    *
 *     graphical                                                                        *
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

#include "graphical.hpp"
#include <algorithm>
#include <cctype>
#include "score_db.hpp"
#include <sstream>

void graphic::Game::get_inputs(network::Client &client)
{
    const Uint8 *state = SDL_GetKeyboardState(nullptr);
    uint8_t flags = 0;

    if (_ui != UiState::InGame) {
        _flags = 0;
        _lastShootPressed = false;
        return;
    }


    bool cTogglePressed = (state[SDL_SCANCODE_C] != 0);
    if (cTogglePressed && !_lastCTogglePressed) {
        _autoFire = !_autoFire;
    }
    _lastCTogglePressed = cTogglePressed;

    auto setIf = [&](SDL_Scancode sc, uint8_t bit) {
        if (state[sc]) flags |= bit;
    };
    setIf(SDL_SCANCODE_SPACE, 0x01);
    setIf(SDL_SCANCODE_UP,    0x02);
    setIf(SDL_SCANCODE_DOWN,  0x04);
    setIf(SDL_SCANCODE_LEFT,  0x08);
    setIf(SDL_SCANCODE_RIGHT, 0x10);
    setIf(SDL_SCANCODE_F,     0x20);
    setIf(SDL_SCANCODE_E,     0x40);
    setIf(SDL_SCANCODE_X,     0x80);

    if (_autoFire) {
        flags |= 0x20;
    }

    bool currentShootPressed = (flags & 0x20) != 0;
    if (currentShootPressed && !_lastShootPressed) {
        playShootSound();
    }
    _lastShootPressed = currentShootPressed;
    
    bool currentXPressed = (flags & 0x80) != 0;
    if (currentXPressed && !_lastXPressed) {
        playXSound();
    }
    _lastXPressed = currentXPressed;


    _flags = flags;
    client.send_inputs(_flags, _timestamp);

    for (const auto& kv : _registry.players) {
        const auto& player = kv.second;
        if (player.alive) {
            ecs::systems::handlePlayerInput(_registry, player.entityId, state);
        }
    }
}

void graphic::Game::manage_data(uint8_t *buffer, int received)
{
    if (received > 0 && buffer[0] != 0x07) {
        std::string msg(reinterpret_cast<char*>(buffer), static_cast<size_t>(received));
        if (msg.rfind("GAME_OVER:", 0) == 0) {
                int playerScore = 0;
                std::string myName = _playerName.empty() ? std::string("Player") : _playerName;
                for (const auto& kv : _registry.players) {
                    const auto& p = kv.second;
                    if (p.name == myName) {
                        playerScore = static_cast<int>(p.xp);
                        break;
                    }
                }
                if (playerScore == 0) {
                    for (const auto& kv : _registry.players) {
                        const auto& p = kv.second;
                        playerScore = std::max(playerScore, static_cast<int>(p.xp));
                    }
                }
                const char* dbpath = "db/best_score.db";
                db_update_best_score_if_better(dbpath, playerScore);
                int best = db_get_best_score(dbpath);

                std::ostringstream ss;
                ss << "Score: " << playerScore << "\n\nBest: " << best;
                _uiCtrl.setGameOverMessage(renderer, ss.str());
                stopBackgroundMusic();
                playGameOverSound();

                _ui = UiState::GameOver;
                _lobbyPingCounter = 0;
                return;
        }
    }

    if (received > 0 && buffer[0] == 0x07) {
        if (ecs::systems::decodeGameState(buffer, static_cast<size_t>(received), _registry)) {
            if (_ui == UiState::Lobby) {
                _ui = UiState::InGame;
                playBackgroundMusic();
            }
            return;
        } else {
            std::cerr << "[ERROR] Failed to decode game state packet" << std::endl;
        }
    }

    ecs::components::Player p;
    if (ecs::systems::decodePlayer(buffer, static_cast<size_t>(received), p)) {
        std::cout << "[DEBUG] Données reçues - Nom: " << p.name
                  << ", ID: " << p.entityId
                  << ", PosX: " << p.posX
                  << ", PosY: " << p.posY
                  << ", PV: " << (int)p.health
                  << ", Alive: " << p.alive << std::endl;
        auto* existingSprite = _registry.getSprite(p.entityId);
        if (!existingSprite) {
            ecs::systems::createPlayerSprite(_registry, p.entityId);
        }
        _registry.upsert(p);
    }
}
