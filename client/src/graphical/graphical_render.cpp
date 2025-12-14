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
#include "../../ecs/system/blink.system.hpp"
#include <algorithm>

static void drawCentered(SDL_Renderer* r, SDL_Texture* tex, int w, int h, int cx, int cy, float scale = 1.f)
{
    if (!r || !tex)
        return;
    SDL_Rect dst{cx - int(w*scale/2), cy - int(h*scale/2), int(w*scale), int(h*scale)};
    SDL_RenderCopy(r, tex, nullptr, &dst);
}

void graphic::Game::render()
{
    switch (_ui) {
        case UiState::MainMenu: {
            _uiCtrl.renderMainMenu(renderer);
            switch (_uiCtrl.consumeMainAction()) {
                case MainAction::Play: {
                    _joinCodeInput.clear();
                    _ui = UiState::EnterCode;
                    break;
                }
                case MainAction::CreateGame: {
                    if (_client) {
                        std::string code; uint16_t udpPort = 0;
                        if (_client->tcp_create_game(_playerName.empty()?"Player":_playerName, code, udpPort) == 0) {
                            if (udpPort)
                                _client->setServerUdpPort(udpPort);
                            _lobbyCode = code;
                            _isHost = true;
                            _uiCtrl.lobbySetHost(true);
                            _uiCtrl.lobbySetCode(_lobbyCode);
                            // Register our UDP endpoint to this lobby on the server
                            _client->send_text(std::string("LOBBY:") + _lobbyCode);
                            _ui = UiState::Lobby;
                        }
                    }
                    break;
                }
                case MainAction::Quit:
                    _running = false; break;
                default:
                    break;
            }
            break;
        }
        case UiState::EnterCode: {
            SDL_StartTextInput();
            SDL_SetRenderDrawColor(renderer, 10, 10, 25, 255);
            SDL_RenderClear(renderer);
            drawTextCenter("Enter lobby code:", _screenW/2, _screenH/2 - 40, SDL_Color{255,255,255,255});
            std::string show = _joinCodeInput;
            drawTextCenter(show.empty()?"_":show.c_str(), _screenW/2, _screenH/2 + 10, SDL_Color{255,255,0,255});
            break;
        }
        case UiState::Lobby: {
            _uiCtrl.renderLobby(renderer);
            // Periodically ping and ensure our endpoint stays bound to the lobby on server side
            if (_client) {
                _lobbyPingCounter++;
                if ((_lobbyPingCounter % 30u) == 0u) { // ~2/sec at ~60fps
                    _client->send_text(std::string("HELLO:") + _lobbyCode);
                }
            }
            if (_isHost && _uiCtrl.consumeLobbyStart()) {
                if (_client) {
                    if (_client->tcp_start_game(_lobbyCode) == 0) {
                        // Host will transition when first snapshot arrives
                    }
                }
            }
            if (_uiCtrl.consumeLobbyBack()) {
                _ui = UiState::MainMenu;
                _isHost = false; _lobbyCode.clear();
            }
            break;
        }
        case UiState::LevelSelect:
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderClear(renderer);
            drawLevelSelect();
            break;
        case UiState::Pause:
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderClear(renderer);
            renderParallax();
            renderSprites(renderer);
            _registry.renderEnemies(renderer, 1);
            _registry.renderProjectiles(renderer, 1);
            _uiCtrl.renderHud(renderer);
            _uiCtrl.renderPause(renderer);
            if (_uiCtrl.consumePauseResume()) _ui = UiState::InGame;
            else if (_uiCtrl.consumeReturnToTitle()) {
                _registry.clear();
                _ui = UiState::MainMenu;
            }
            break;
        case UiState::GameOver:
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderClear(renderer);
            renderParallax();
            renderSprites(renderer);
            _registry.renderEnemies(renderer, 1);
            _registry.renderProjectiles(renderer, 1);
            _uiCtrl.renderHud(renderer);
            _uiCtrl.renderGameOver(renderer);
            if (_uiCtrl.consumeGameOverReturnToTitle()) {
                _registry.clear();
                _ui = UiState::MainMenu;
            }
            break;
        case UiState::InGame:
            SDL_SetRenderDrawColor(renderer, 20, 20, 20, 255);
            SDL_RenderClear(renderer);
            renderParallax();
            renderSprites(renderer);
            _registry.renderEnemies(renderer, 1);
            _registry.renderProjectiles(renderer, 1);
            drawHud();
            printAllPlayersDebug();
            break;
    }
    SDL_RenderPresent(renderer);
}

void graphic::Game::drawMainMenu()
{
    if (_bg.tex)
        drawCentered(renderer, _bg.tex, _bg.w, _bg.h, _screenW/2, _screenH/2, 2.0f);
    SDL_SetRenderDrawColor(renderer, 60, 180, 240, 255);
    SDL_Rect title{_screenW/2 - 180, 70, 360, 60};
    SDL_RenderFillRect(renderer, &title);
    drawTextCenter("R-TYPE", _screenW/2, 100, SDL_Color{255,255,255,255});
    if (_btnStart.tex)
        drawCentered(renderer, _btnStart.tex, _btnStart.w, _btnStart.h, _screenW/2, _screenH/2, 0.5f);
    if (_btnQuit.tex)
        drawCentered(renderer, _btnQuit.tex, _btnQuit.w, _screenW/2, _screenH/2 + 120, 0.5f);
}

void graphic::Game::drawLevelSelect()
{
    int cols = 3;
    int spacing = 30;
    int tw = 160, th = 90;
    int startX = (_screenW - (cols*tw + (cols-1)*spacing)) / 2;
    int y = 120;

    for (int i=0; i<6; ++i) {
        int row = i / cols;
        int col = i % cols;
        SDL_Rect box{startX + col*(tw+spacing), y + row*(th+spacing), tw, th};
        SDL_SetRenderDrawColor(renderer, 200, 200, 200, 255);
        SDL_RenderDrawRect(renderer, &box);
        if (_levelThumb.tex) {
            SDL_Rect dst = box;
            SDL_RenderCopy(renderer, _levelThumb.tex, nullptr, &dst);
        }
    }
}

void graphic::Game::drawPause()
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_Rect overlay{0,0,_screenW,_screenH};
    SDL_RenderFillRect(renderer, &overlay);
}

void graphic::Game::drawGameOver()
{
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_Rect overlay{0,0,_screenW,_screenH};
    SDL_RenderFillRect(renderer, &overlay);
}

void graphic::Game::drawHud()
{
    int lines = static_cast<int>(_registry.players.size());
    int lineHeight = 24;
    int padding = 8;
    int hudHeight = std::max(40, padding * 2 + lines * lineHeight);

    SDL_SetRenderDrawColor(renderer, 40, 40, 40, 220);
    SDL_Rect bar{0, 0, _screenW, hudHeight};
    SDL_RenderFillRect(renderer, &bar);

    int y = padding;
    SDL_Color white{255,255,255,255};
    for (const auto& kv : _registry.players) {
        const auto& p = kv.second;
        std::string line = p.name.empty() ? ("Player " + std::to_string(p.entityId)) : p.name;
        line += "  Lvl: " + std::to_string(static_cast<int>(p.level));
        line += "  XP: " + std::to_string(static_cast<int>(p.xp));
        line += "  HP: " + std::to_string(static_cast<int>(p.health));
        drawText(line, 10, y, white);
        y += lineHeight;
    }
}

void graphic::Game::renderSprites(SDL_Renderer *renderer)
{
    if (!renderer) return;
    
    for (const auto& kv : _registry.sprites) {
        const auto& sprite = kv.second;
        
        if (!sprite.visible) continue;
        
        SDL_Texture* texture = getTexture(sprite.texturePath);
        if (!texture) continue;
        
        float posX = 0, posY = 0;
        bool entityExists = false;
        
        auto* player = _registry.getPlayer(sprite.entityId);
        if (player && player->alive) {
            if (!ecs::systems::shouldRenderBlinkingPlayer(*player)) {
                continue;
            }
            posX = static_cast<float>(player->posX);
            posY = static_cast<float>(player->posY);
            entityExists = true;
        } else {
            auto* projectile = _registry.getProjectile(sprite.entityId);
            if (projectile && projectile->active) {
                posX = projectile->posX;
                posY = projectile->posY;
                entityExists = true;
            } else {
                auto* enemy = _registry.getEnemy(sprite.entityId);
                if (enemy && enemy->alive) {
                    posX = static_cast<float>(enemy->posX);
                    posY = static_cast<float>(enemy->posY);
                    entityExists = true;
                }
            }
        }
        
        if (!entityExists) continue;
        
        int textureW, textureH;
        SDL_QueryTexture(texture, nullptr, nullptr, &textureW, &textureH);
        
        SDL_Rect srcRect {
            sprite.srcX,
            sprite.srcY,
            sprite.srcW > 0 ? sprite.srcW : textureW,
            sprite.srcH > 0 ? sprite.srcH : textureH
        };
        SDL_Rect dstRect {
            static_cast<int>(posX - (srcRect.w * sprite.scale) / 2),
            static_cast<int>(posY - (srcRect.h * sprite.scale) / 2),
            static_cast<int>(srcRect.w * sprite.scale),
            static_cast<int>(srcRect.h * sprite.scale)
        };
        
        if (sprite.rotation != 0.0f) {
            SDL_Point center = { 
                static_cast<int>((srcRect.w * sprite.scale) / 2), 
                static_cast<int>((srcRect.h * sprite.scale) / 2) 
            };
            SDL_RenderCopyEx(renderer, texture, &srcRect, &dstRect, sprite.rotation, &center, SDL_FLIP_NONE);
        } else {
            SDL_RenderCopy(renderer, texture, &srcRect, &dstRect);
        }
    }
}
