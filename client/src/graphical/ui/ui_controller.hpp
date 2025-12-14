#pragma once

#include <SDL.h>
#include <string>
#include "main_menu.hpp"
#include "pause_menu.hpp"
#include "lobby_menu.hpp"
#include "gameOver.hpp"

namespace graphic {
    namespace ui {

        enum class UiState {
            MainMenu,
            LevelSelect,
            Pause,
            InGame,
            Lobby,
            EnterCode,
            GameOver
        };

        class UiController {
            public:
                bool init(
                    SDL_Renderer* r,
                    int screenW,
                    int screenH,
                    const char* fontPath,
                    int titlePx,
                    const char* buttonSpritePath,
                    int pausePx
                );
                void shutdown();
                void handleEvent(const SDL_Event& ev, UiState& state, bool& running);
                void renderMainMenu(SDL_Renderer* r);
                MainAction consumeMainAction();
                void renderLevelSelect(SDL_Renderer* r);
                void renderPause(SDL_Renderer* r);
                bool consumePauseResume();
                bool consumeReturnToTitle();
                void renderHud(SDL_Renderer* r);
                // Lobby UI
                void lobbyInit(const char* fontPath, int px);
                void lobbySetHost(bool isHost);
                void lobbySetCode(const std::string& code);
                void renderLobby(SDL_Renderer* r);
                bool consumeLobbyStart();
                bool consumeLobbyBack();
                // === Game Over ===
                void renderGameOver(SDL_Renderer* r);
                // Update the Game Over screen text (renderer required to rebuild texture)
                void setGameOverMessage(SDL_Renderer* r, const std::string& msg);
                bool consumeGameOverReturnToTitle();

            private:
                MainMenu _mainMenu;
                PauseMenu _pauseMenu;
                LobbyMenu _lobbyMenu;
                GameOverMenu _gameOver;
                int _screenW{1280};
                int _screenH{720};
        };
    }
}
