/*
** EPITECH PROJECT, 2025
** R-TYPE
** File description:
** Graphical events methods implementation
*/

#include "graphical.hpp"
#include <cctype>

void graphic::Game::handleEnterCodeEvent(const SDL_Event& ev)
{
    if (ev.type == SDL_KEYDOWN) {
        if (ev.key.keysym.sym == SDLK_ESCAPE) {
            _ui = UiState::MainMenu;
            return;
        }
        if (ev.key.keysym.sym == SDLK_BACKSPACE) {
            if (!_joinCodeInput.empty())
                _joinCodeInput.pop_back();
            return;
        }
        if (ev.key.keysym.sym == SDLK_RETURN) {
            if (_client && !_joinCodeInput.empty()) {
                uint16_t udpPort = 0;
                if (_client->tcp_join_game(_joinCodeInput, _playerName.empty()?"Player":_playerName, udpPort) == 0) {
                    SDL_StopTextInput();
                    if (udpPort)
                        _client->setServerUdpPort(udpPort);
                    _isHost = false;
                    _lobbyCode = _joinCodeInput;
                    _uiCtrl.lobbySetHost(false);
                    _uiCtrl.lobbySetCode(_lobbyCode);
                    // Register our UDP endpoint to this lobby on the server
                    _client->send_text(std::string("LOBBY:") + _lobbyCode);
                    _ui = UiState::Lobby;
                }
            }
            return;
        }
    } else if (ev.type == SDL_TEXTINPUT) {
        if (_joinCodeInput.size() < 8) {
            std::string t = ev.text.text;
            for (char c : t) {
                if (std::isalnum((unsigned char)c))
                    _joinCodeInput.push_back(std::toupper((unsigned char)c));
            }
        }
    }
}

void graphic::Game::handleInGameEvent(const SDL_Event& ev)
{
    if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
        _ui = UiState::Pause;
        _flags = 0;
    }
}

void graphic::Game::handlePauseEvent(const SDL_Event& ev, bool &running)
{
    if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) {
        _ui = UiState::InGame;
        return;
    }
    _uiCtrl.handleEvent(ev, _ui, running);
}

void graphic::Game::handleGameOverEvent(const SDL_Event& ev, bool &running)
{
    _uiCtrl.handleEvent(ev, _ui, running);
}

void graphic::Game::manage_events(void)
{
    UiState prevUi = _ui;
    while (SDL_PollEvent(&_event)) {
        if (_event.type == SDL_QUIT) {
            _running = false;
            continue;
        }
        switch (_ui) {
            case UiState::MainMenu:
                _uiCtrl.handleEvent(_event, _ui, _running);
                break;
            case UiState::EnterCode:
                handleEnterCodeEvent(_event);
                break;
            case UiState::InGame:
                handleInGameEvent(_event);
                break;
            case UiState::Pause:
                handlePauseEvent(_event, _running);
                break;
            case UiState::GameOver:
                handleGameOverEvent(_event, _running);
                break;
            case UiState::Lobby:
                _uiCtrl.handleEvent(_event, _ui, _running);
                break;
            default: break;
        }
    }
    if (prevUi == UiState::InGame && _ui != UiState::InGame) {
        stopBackgroundMusic();
    } else if (prevUi != UiState::InGame && _ui == UiState::InGame) {
        playBackgroundMusic();
    }
}
